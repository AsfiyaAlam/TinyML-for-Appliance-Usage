"""Audit states, starts and split boundaries independently from the CSVs."""
from pathlib import Path
import pandas as pd

root=Path(__file__).resolve().parents[2]/'data/hostel/semester'
df=pd.read_csv(root/'hostel_84days_5min.csv',parse_dates=['timestamp']).set_index('timestamp')
ev=pd.read_csv(root/'switch_events.csv',parse_dates=['timestamp'])
schedule=pd.read_csv(root/'scenario.csv')
assert df.index.equals(pd.date_range('2026-09-07',tz='Asia/Karachi',periods=24192,freq='5min').tz_convert(df.index.tz))
assert ev.timestamp.is_monotonic_increasing and not ev.duplicated(['timestamp','appliance']).any()
assert df.split.tolist()==['train']*16128+['validation']*4032+['test']*4032
assert df.ldr_dark.isin([0,1]).all() and df.pir_count_5min.iloc[1:].between(0,5).all()
assert df.source.eq('synthetic_hostel_12w').all()
starts=ev[ev.state==1]
for row in schedule.itertuples():
    personal=starts[(starts.simulated_starter=='A')&(starts.timestamp.dt.strftime('%Y-%m-%d')==row.date)]
    if row.student_slot=='away':
        assert personal.empty
    if row.student_slot in ('first','second'):
        boils=personal[(personal.appliance=='kettle')&(personal.timestamp.dt.hour<12)]
        assert len(boils)==int(row.morning_kettle!='missed')
        if row.morning_kettle=='late':
            assert row.actual_leave>row.planned_leave
summary=[]
for device in ('light','charger','kettle'):
    switches=ev[ev.appliance==device].set_index('timestamp').state
    assert switches.iloc[0]==1 and switches.diff().abs().dropna().eq(1).all()
    actual=switches.reindex(df.index,method='ffill').fillna(0).astype(int)
    assert actual.equals(df[device+'_current_state'])
    for name,block in df.groupby('split',sort=False):
        left=block.index[0]
        right=block.index[-1]+pd.Timedelta(minutes=5)
        y=block[device+'_start_next_60min']
        eligible=actual.loc[block.index].eq(0)&(block.index+pd.Timedelta(hours=1)<right)
        assert eligible.equals(y.notna())
        hits=pd.Series(False,index=block.index)
        edges=switches[(switches.index>=left)&(switches.index<right)&(switches==1)]
        for event in edges.index:
            hits.loc[(hits.index>=event-pd.Timedelta(hours=1))&(hits.index<event)]=True
        assert y[eligible].eq(hits[eligible]).all()
        summary.append([device,name,len(block),len(edges),int(y.count()),int(y.sum())])
stats=pd.DataFrame(summary,columns=['device','split','rows','starts','eligible','positive_windows'])
stats.to_csv(root/'counts.csv',index=False)
print(stats.to_string(index=False))
print(stats.groupby('device').starts.sum())
print('PASS')
