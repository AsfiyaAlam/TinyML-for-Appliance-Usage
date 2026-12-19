"""Cross-check derived records against the untouched semester and audit weekly labels."""
import hashlib
import json
import numpy as np
import pandas as pd
from build import BASE, DEVICES, OUT, ORIGIN, read, stamp
from replay import explicit_feedback

schema=json.loads((OUT/"schema.json").read_text())
for name,digest in schema["source_sha256"].items():
    assert hashlib.sha256((BASE/name).read_bytes()).hexdigest()==digest
e=pd.read_csv(OUT/"events.csv",parse_dates=["timestamp"])
q=pd.read_csv(OUT/"opportunities.csv",parse_dates=["timestamp","expires_at"])
grid=pd.read_csv(BASE/"hostel_84days_5min.csv",parse_dates=["timestamp"])
switch=pd.read_csv(BASE/"switch_events.csv",parse_dates=["timestamp"])
assert e.timestamp.is_monotonic_increasing and e.event_id.is_unique
assert q.timestamp.is_monotonic_increasing and q.timestamp.is_unique and q.opportunity_id.is_unique
assert q.expires_at.eq(q.timestamp+pd.Timedelta(hours=1)).all()
assert len(schema["inputs"])==28 and np.isfinite(q[schema["inputs"]]).all().all()
assert not set(schema["inputs"]) & set(schema["targets"]+["split","week","timestamp","actual_leave","simulated_starter"])
for table in [e,q]:
    assert table.week.eq((table.timestamp-ORIGIN).dt.days//7+1).all()
    assert table.split.eq(np.where(table.week<=8,"train",np.where(table.week<=10,"validation","test"))).all()
trigger=q[["trigger_event_ids","timestamp"]].copy()
trigger["trigger_event_ids"]=trigger.trigger_event_ids.str.split("|",regex=False)
trigger=trigger.explode("trigger_event_ids")
assert trigger.trigger_event_ids.is_unique
assert trigger.trigger_event_ids.map(e.set_index("event_id").timestamp).eq(trigger.timestamp).all()
manual=e[e.source=="manual"].reset_index(drop=True)
assert manual.timestamp.equals(switch.timestamp) and manual.appliance.equals(switch.appliance)
assert manual.value.eq(switch.state).all()
assert ((manual.event_type=="manual_on")==manual.value.eq(1)).all()
pulses=pd.DatetimeIndex(e.loc[e.event_type=="motion_pulse","timestamp"])
seen=pulses.searchsorted(grid.timestamp,side="right")
np.testing.assert_array_equal(np.diff(seen),grid.pir_count_5min.iloc[1:])
for table in [grid,q]:
    ticks=pd.DatetimeIndex(table.timestamp)
    levels=e[e.source=="ldr"].set_index("timestamp").value.reindex(ticks,method="ffill")
    np.testing.assert_array_equal(levels,table.ldr_dark)
    last=pd.Series(pulses,index=pulses).reindex(ticks,method="ffill")
    ages=(ticks-last).dt.total_seconds()
    if table is grid:
        np.testing.assert_allclose((ages/60).round(2),grid.minutes_since_motion,equal_nan=True)
    else:
        np.testing.assert_allclose((ages/7200).clip(upper=1).fillna(1),q.motion_age,atol=1e-6)
        n=pulses.searchsorted(ticks,side="right")-pulses.searchsorted(ticks-pd.Timedelta(minutes=15),side="right")
        np.testing.assert_allclose(np.minimum(n,10)/10,q.motion_count_15m)
weekly=[]
for w in range(1,13):
    data=q[q.week==w]
    row=dict(week=w,split=data.split.iloc[0],events=int(e.week.eq(w).sum()),opportunities=len(data))
    weekly.append(row)
for d in DEVICES:
    edges=switch[switch.appliance==d].set_index("timestamp").state
    starts=edges[edges==1].index
    state=edges.reindex(q.timestamp,method="ffill").fillna(0)
    np.testing.assert_array_equal(state,q[d+"_on"])
    y=q[d+"_start_next_60min"]
    ok=(state.to_numpy()==0)&(q.expires_at<ORIGIN+pd.to_timedelta(q.week*7,unit="D"))
    assert y.notna().eq(ok).all()
    expected=np.zeros(len(q),dtype=bool)
    for w,row in enumerate(weekly,1):
        subset=starts[(starts-ORIGIN).days//7+1==w]
        reachable=0
        for t in subset:
            match=ok & (q.timestamp<t) & (q.expires_at>=t)
            expected |= match.to_numpy()
            reachable+=int(match.any())
        row[d+"_starts"]=len(subset)
        row[d+"_reachable"]=reachable
        row[d+"_eligible"]=int((ok & q.week.eq(w)).sum())
        row[d+"_positive"]=int((expected & q.week.eq(w)).sum())
    assert y[ok].eq(expected[ok]).all()
    print(d,len(starts),"starts",sum(r[d+"_reachable"] for r in weekly),"reachable",int(y.sum()),"positive",int(y.eq(0).sum()),"negative")
checks=pd.read_csv(OUT/"reminder_checks.csv",parse_dates=["timestamp","planned_leave"])
plans=pd.read_csv(BASE/"scenario.csv").dropna(subset=["planned_leave"])
assert len(checks)==len(plans)==60
assert checks.planned_leave.dt.strftime("%Y-%m-%d %H:%M").tolist()==(plans.date+" "+plans.planned_leave).tolist()
assert (checks.planned_leave-checks.timestamp).eq(pd.Timedelta(minutes=20)).all()
for r in checks.itertuples():
    morning=r.timestamp.normalize()+pd.Timedelta(hours=4)
    assert r.reminder_due==int(not ((starts>=morning)&(starts<=r.timestamp)).any())
feedback=read(OUT/"replay/feedback.csv")
predictions=read(OUT/"replay/predictions.csv")
issued={p["prediction_id"]:p for p in predictions if p["recommended"]=="1"}
assert set(p["opportunity_id"] for p in predictions)<=set(q[q.week<=8].opportunity_id)
final=[f["prediction_id"] for f in feedback if f["outcome"] in ("matched","expired","unresolved")]
assert sorted(final)==sorted(issued)
ids=[f["event_id"] for f in feedback if f["event_id"]]
assert sorted(ids)==sorted(e.loc[(e.week<=8)&(e.event_type=="manual_on"),"event_id"])
for f in feedback:
    if f["outcome"]=="matched":
        p=issued[f["prediction_id"]]
        assert p["appliance"]==f["appliance"] and p["timestamp"]<f["timestamp"]<=p["expires_at"]
# Unit fixtures only, never written to the dataset.
action=dict(action_id="A",appliance="light",timestamp=stamp(0),prediction_id="P",
            model_version="test",type="indicator_auto",value=1)
user=dict(action_id="A",appliance="light",timestamp=stamp(12),event_id="U",event_type="override",
          source="button",data_source="test",value=0)
assert explicit_feedback(action,user)["response_seconds"]==12
for response in ("accepted","rejected"):
    assert explicit_feedback(dict(action,type="recommendation"),dict(user,event_type=response))["outcome"]==response
try:
    explicit_feedback(action,dict(user,event_type="manual_off"))
except ValueError:
    pass
else:
    raise AssertionError("Normal OFF was classified as an override")
pd.DataFrame(weekly).to_csv(OUT/"weekly_counts.csv",index=False)
print("PASS source fidelity, trigger links, feature checks, all 60-minute labels, weekly boundaries and feedback accounting")
