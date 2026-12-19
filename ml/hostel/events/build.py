"""Materialize the existing hostel simulation as an event stream and causal ML rows."""
import csv
import hashlib
import json
import math
import runpy
import shutil
import tempfile
from bisect import bisect_right
from collections import defaultdict
from datetime import datetime, timedelta
from itertools import groupby
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
BASE = ROOT / "data/hostel/semester"
OUT = ROOT / "data/hostel/events"
ORIGIN = datetime.fromisoformat("2026-09-07T00:00:00+05:00")
DAY, WEEK, H = 86400, 604800, 3600
END = 12 * WEEK
DEVICES = ("light", "charger", "kettle")
SOURCE = "hostel_synthetic_events"
SEED_FILES = ("hostel_84days_5min.csv", "switch_events.csv", "scenario.csv")


def read(path):
    with path.open() as f:
        return list(csv.DictReader(f))


def write(path, rows, fields=None):
    with path.open("w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=fields or list(rows[0]), lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


def stamp(t):
    return (ORIGIN + timedelta(seconds=int(t))).isoformat()


def seconds(timestamp):
    return int((datetime.fromisoformat(timestamp) - ORIGIN).total_seconds())


def metadata(t):
    w = t // WEEK + 1
    return dict(timestamp=stamp(t), week=w, split="train" if w <= 8 else "validation" if w <= 10 else "test")


def recover():
    # Original CSVs contain aggregated PIR counts. Only use the original simulator's
    # finer resolution when its full output reproduces all three source files.
    with tempfile.TemporaryDirectory() as tmp:
        script = Path(tmp) / "ml/hostel/semester.py"
        script.parent.mkdir(parents=True)
        shutil.copyfile(ROOT / "ml/hostel/semester.py", script)
        sim = runpy.run_path(str(script))
        for name in SEED_FILES:
            if (sim["out"]/name).read_bytes() != (BASE/name).read_bytes():
                raise ValueError(f"Replay mismatch for {name}. Refusing to mix histories.")
        return list(map(int, sim["seconds"])), sim["dawn"], sim["dusk"]


def build_events():
    pulses, dawn, dusk = recover()
    stream = defaultdict(list)
    plans = {}
    for row in read(BASE/"switch_events.csv"):
        t = seconds(row["timestamp"])
        stream[t].append(("manual", "manual_on" if row["state"]=="1" else "manual_off",
                          row["appliance"], int(row["state"])))
    for day, row in enumerate(read(BASE/"scenario.csv")):
        base = day * DAY
        # Only the intended timetable is known at the start of a day.
        assert row["date"] == stamp(base)[:10]
        if row["planned_leave"]:
            hour, minute = map(int, row["planned_leave"].split(":"))
            plans[day] = base + 3600*hour + 60*minute
            for offset, kind in [(110,"charge_check"), (50,"morning_check"), (20,"kettle_check")]:
                stream[plans[day] - offset*60].append(("rtc", kind, "", ""))
        # Applies every day, even when the primary student is away.
        stream[base+18*H+1800].append(("rtc","evening_check","",""))
        for minute in (dawn[day], dusk[day]):
            stream[base+minute*60]  # reevaluate D0 only at potential changes
    for i,t in enumerate(pulses):
        stream[t].append(("pir","motion_pulse","",1))
        if t+1200<END and (i+1==len(pulses) or pulses[i+1]>t+1200):
            stream[t+1200].append(("rtc","inactivity_20m","",""))
    stream[0].append(("system","initial_state","",""))
    light = 0
    last_dark = None
    events = []
    for t,era in sorted(stream.items()):
        for _,_,d,v in era:
            if d=="light":
                light=v
        day, sec = divmod(t, DAY)
        dark = int(not light and not (dawn[day]*60<=sec<dusk[day]*60))
        if dark!=last_dark:
            era.append(("ldr","dark_detected" if dark else "bright_detected","",dark))
            last_dark=dark
        for source,kind,device,value in era:
            events.append(dict(event_id=f"E{len(events)+1:06}", **metadata(t), event_type=kind,
                               appliance=device, value=value, source=source, data_source=SOURCE))
    return events, plans


def age(t,last,cap):
    return min(t-last,cap)/cap if last is not None else 1.0


def features(events, plans):
    """Process all simultaneous events before forecasting. Never consult future edges."""
    starts={d:[] for d in DEVICES}
    on=dict.fromkeys(DEVICES,0)
    stops=dict.fromkeys(DEVICES,None)
    motion=[]
    dark=None
    decisions=[]
    reminders=[]
    for timestamp,group in groupby(events,key=lambda e:e["timestamp"]):
        t=seconds(timestamp)
        day,sec=divmod(t,DAY)
        triggers=[]
        for e in group:
            kind=e["event_type"]
            d=e["appliance"]
            if kind=="motion_pulse":
                new_burst=not motion or t-motion[-1]>=300
                motion.append(t)
                if not new_burst:
                    continue
                kind="motion_resumed"
            elif e["source"]=="ldr":
                dark=int(e["value"])
                if not t:
                    continue
            elif d:
                assert on[d]!=int(e["value"])
                on[d]=int(e["value"])
                if on[d]:
                    starts[d].append(t)
                else:
                    stops[d]=t
            elif kind=="initial_state":
                continue
            triggers.append((e["event_id"],kind))
        if not triggers:
            continue
        kinds=[kind for _,kind in triggers]
        plan=plans.get(day)
        kettle_used=int(bool(starts["kettle"]) and starts["kettle"][-1]>=day*DAY+4*H)
        if "kettle_check" in kinds:
            reminders.append(dict(**metadata(t),planned_leave=stamp(plan),check_event_id=next(
                i for i,k in triggers if k=="kettle_check"),kettle_started_since_0400=kettle_used,
                reminder_due=int(not kettle_used and not on["kettle"]),data_source=SOURCE))
        if all(on.values()):
            continue
        row=dict(opportunity_id=f"Q{len(decisions)+1:06}",**metadata(t),
                 trigger_event_ids="|".join(i for i,_ in triggers),trigger="|".join(kinds),
                 expires_at=stamp(t+H),data_source=SOURCE)
        def trig(x):
            return round(x,7)
        x=dict(time_sin=trig(math.sin(math.tau*sec/DAY)),time_cos=trig(math.cos(math.tau*sec/DAY)),
               weekday_sin=trig(math.sin(math.tau*(day%7)/7)),weekday_cos=trig(math.cos(math.tau*(day%7)/7)),
               weekend=int(day%7>=5),has_class=int(plan is not None),
               departure_in_3h=round(max(0,1-(plan-t)/(3*H)),6) if plan and t<=plan else 0,
               kettle_used_since_0400=kettle_used,ldr_dark=dark,
               motion_age=round(age(t,motion[-1] if motion else None,7200),6),
               motion_count_15m=min(10,len(motion)-bisect_right(motion,t-900))/10,
               motion_resumed=int("motion_resumed" in kinds),history_days=min(7,day)/7)
        for d in DEVICES:
            s=starts[d]
            x[d+"_on"]=on[d]
            x[d+"_start_age"]=round(age(t,s[-1] if s else None,DAY),6)
            x[d+"_off_age"]=round(age(t,stops[d],DAY),6)
            x[d+"_starts_24h"]=min(5,len(s)-bisect_right(s,t-DAY))/5
            # Fraction of prior days with a start in the corresponding hour.
            anchors=[t-k*DAY for k in range(1,min(7,day)+1)]
            hits=sum(bisect_right(s,u+H)>bisect_right(s,u) for u in anchors)
            x[d+"_usual_hour"]=round(hits/max(1,len(anchors)),6)
        decisions.append({**row,**x})
    return decisions, reminders, list(x)


def label(decisions,events):
    # Outcome pass is separate. Keep the last incomplete hour of every weekly
    # export unlabelled so a weekly update cannot use the following week's data.
    times={d:[] for d in DEVICES}
    for e in events:
        if e["event_type"]=="manual_on":
            times[e["appliance"]].append(seconds(e["timestamp"]))
    for row in decisions:
        t=seconds(row["timestamp"])
        for d,s in times.items():
            ok=not row[d+"_on"] and t+H<row["week"]*WEEK
            row[d+"_start_next_60min"]=int(bisect_right(s,t+H)>bisect_right(s,t)) if ok else None


def main():
    OUT.mkdir(exist_ok=True,parents=True)
    events,plans=build_events()
    decisions,reminders,inputs=features(events,plans)
    prefix=[e for e in events if seconds(e["timestamp"])<4*WEEK+12345]
    earlier=features(prefix,plans)[0]
    assert earlier==decisions[:len(earlier)]
    label(decisions,events)
    write(OUT/"events.csv",events)
    write(OUT/"opportunities.csv",decisions)
    write(OUT/"reminder_checks.csv",reminders)
    contract=dict(inputs=inputs,targets=[d+"_start_next_60min" for d in DEVICES],
                  horizon_seconds=H, timezone="Asia/Karachi",source=SOURCE,
                  source_sha256={name:hashlib.sha256((BASE/name).read_bytes()).hexdigest() for name in SEED_FILES})
    (OUT/"schema.json").write_text(json.dumps(contract,indent=2)+"\n")
    print(len(events),"events",len(decisions),"opportunities",len(inputs),"inputs",len(reminders),"checks")


if __name__=="__main__":
    main()
