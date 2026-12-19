"""Build the offline hostel routine viewer from the finalized event dataset."""
import csv
import json
from pathlib import Path
from datetime import datetime

ROOT = Path(__file__).resolve().parents[3]
DATA = ROOT / "data/hostel"
REPORT = ROOT / "docs/reports"
REPORT.mkdir(parents=True,exist_ok=True)

def read(name):
    with (DATA/name).open() as f:
        return list(csv.DictReader(f))

def minute(clock):
    if not clock:
        return None
    h,m=map(int,clock.split(':'))
    return h*60+m

def prepare():
    days=[]
    for s in read("semester/scenario.csv"):
        days.append(dict(date=s["date"],slot=s["student_slot"],plan=minute(s["planned_leave"]),
                         leave=minute(s["actual_leave"]),back=minute(s["student_return"]),
                         B=minute(s["B_leave"]),C=minute(s["C_wake"]),boil=s["morning_kettle"],
                         pir=[0]*96, opp=[0]*96, dark=[], sessions=[]))
    origin=datetime.fromisoformat(days[0]["date"]+"T00:00:00+05:00")
    def when(e):
        dt=datetime.fromisoformat(e["timestamp"])-origin
        return dt.days,dt.seconds//60

    for r in read('events/reminder_checks.csv'):
        i,m=when(r)
        days[i]['reminder']=int(r['reminder_due'])
        assert m==days[i]['plan']-20
    for r in read('events/opportunities.csv'):
        i,m=when(r)
        days[i]['opp'][m//15]+=1

    switches=iter(read('semester/switch_events.csv'))
    opened={}
    def finish(key,end):
        start,actor=opened.pop(key)
        assert end>start
        for i in range(start//1440,(end-1)//1440+1):
            a,b=start-i*1440,end-i*1440
            if key=="dark":
                days[i]["dark"].append([a,b])
            else:
                days[i]['sessions'].append([key,a,b,actor])
    for e in read('events/events.csv'):
        i,m=when(e)
        t=i*1440+m
        if e['source']=='pir':
            days[i]['pir'][m//15]+=1
        elif e['source']=='ldr':
            if e['value']=='1':
                opened['dark']=(t,None)
            else:
                finish('dark',t)
        elif e['source']=='manual':
            s=next(switches)
            d=e['appliance']
            assert (s['timestamp'],s['appliance'],s['state'])==(e['timestamp'],d,e['value'])
            if e['value']=='1':
                assert d not in opened
                opened[d]=(t,s['simulated_starter'])
            else:
                finish(d,t)
    assert next(switches,None) is None
    for key in list(opened):
        finish(key,len(days)*1440)
    assert len(days)==84 and sum(a>=0 for day in days for _,a,b,u in day['sessions'])==432
    for day in days:
        day['sessions'].sort(key=lambda row:row[1])
        day['lit']=any(k=='light' and a<day['back']<=b for k,a,b,u in day['sessions']) if day['back'] else None
    return days

if __name__=="__main__":
    days=prepare()
    html=Path(__file__).with_name('routine.html').read_text()
    (REPORT/'routine.html').write_text(html.replace('__DAYS__',json.dumps(days,separators=(',',':'))))
