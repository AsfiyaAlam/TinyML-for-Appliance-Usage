"""Twelve simulated weeks in one shared room. Integer times are minutes from Monday."""
from pathlib import Path
from random import Random
import numpy as np
import pandas as pd

out=Path(__file__).resolve().parents[2]/'data/hostel/semester'
out.mkdir(parents=True,exist_ok=True)
rng=Random(75103)
sensors=np.random.default_rng(75104)
start=pd.Timestamp('2026-09-07',tz='Asia/Karachi')
days=84
limit=days*1440
devices=['light','charger','kettle']
def stamp(m):
    return (start+pd.Timedelta(minutes=int(m))).isoformat()
def jitter(center,sd):
    return round(rng.gauss(center,sd))
def clock(m):
    return f'{m//60:02d}:{m%60:02d}' if m is not None else ''

# Weekend trips start on Friday after the student's evening return.
trips={0,3,5,8,11}
plans=[]
spans=[]
proposed=[]
dawn=[]
dusk=[]
for day in range(days):
    week,wd=divmod(day,7)
    base=day*1440
    trip=week in trips
    def awake(person,a,b):
        assert a<b
        spans.append((base+a,base+b,person))
    def use(device,a,b,person):
        assert a<b
        proposed.append((base+a,base+b,device,person))
    sunrise=jitter(370+day*.72,9)
    sunset=jitter(1105-day*.92,12)
    dawn.append(sunrise)
    dusk.append(sunset)
    plan=leave=None
    a_back=None
    morning='no_class'
    if wd<5:
        slot=['first','second','first','second','first'][wd]
        if rng.random()<.09:
            slot='first' if slot=='second' else 'second'
        plan=470 if slot=='first' else 580
        wake=plan-rng.randint(76,123)
        leave=jitter(plan,4)
        choice=rng.random()
        if choice<.16:
            morning='missed'
        else:
            morning='late' if choice<.34 else 'usual'
            if morning=='late':
                boil=plan+rng.randint(-3,6)
                leave=boil+rng.randint(10,16)
            else:
                boil=plan-rng.randint(21,45)
            use('kettle',boil,boil+rng.randint(4,7),'A')
        awake('A',wake,leave)
        if rng.random()<.95:
            plug=wake+rng.randint(1,9)
            use('charger',plug,min(leave-rng.randint(1,5),plug+rng.randint(78,120)),'A')
        a_back=jitter(1140,15)
    elif trip:
        slot='away' if wd==5 else 'return'
        if wd==6:
            a_back=jitter(1140,26)
    else:
        slot='weekend'
        wake=jitter(565,33)
        awake('A',wake,815)
        if rng.random()<.7:
            use('charger',wake+10,wake+rng.randint(80,122),'A')
        if rng.random()<.79:
            use('kettle',wake+28,wake+34,'A')
        a_back=jitter(1100,32)
    if a_back is not None:
        stop=1290+rng.randint(-12,14) if trip and wd==4 else rng.randint(1390,1490)
        awake('A',a_back,stop)
        if rng.random()<.93:
            plug=a_back+(rng.randint(1,5) if rng.random()<.87 else rng.randint(10,26))
            use('charger',plug,min(stop-1,plug+rng.randint(63,118)),'A')
        if rng.random()<.72:
            boil=rng.randint(a_back+23,stop-12)
            use('kettle',boil,boil+rng.randint(4,7),'A')

    # B has a different timetable. C often sleeps through the morning.
    b_leave=jitter([580,470,580,470,580,687,710][wd],9)
    b_wake=b_leave-rng.randint(68,110)
    awake('B',b_wake,b_leave)
    b_back=jitter(1018 if rng.random()<.59 else 1205,19)
    awake('B',b_back,rng.randint(1350,1495))
    c_wake=rng.randint(740,955)
    c_out=c_wake+rng.randint(55,119)
    c_back=rng.randint(1080,1250)
    awake('C',c_wake,c_out)
    awake('C',c_back,rng.randint(1430,1570))
    if rng.random()<(.48 if trip and wd==5 else .12):
        use('charger',c_wake+4,c_out-2,'C')
    if rng.random()<.15:
        use('kettle',c_wake+17,c_wake+23,'C')
    if rng.random()<.11:
        use('kettle',b_back+18,b_back+23,'B')
    plans.append([stamp(base)[:10],week+1,slot,clock(plan),clock(leave),clock(a_back),morning,
                  int(trip and wd==4),clock(b_leave),clock(c_wake)])

# Light follows the first person needing it and the last active occupant at night.
# People can leave it on across gaps. No independent toggles every five minutes.
present=np.zeros((limit,3),dtype=bool)
for a,b,p in spans:
    present[a:b,ord(p)-65]=True
for day in range(days):
    origin=day*1440
    room=present[origin:origin+1440]
    morning=np.flatnonzero(room[300:720].any(axis=1))+300
    if len(morning) and (morning[0]<dawn[day]+24 or rng.random()<.22):
        a=morning[0]+rng.randint(1,5)
        b=min(morning[-1],max(a+16,dawn[day]+rng.randint(10,88)))
        b=morning[morning<=b][-1]
        proposed.append((origin+a,origin+b,'light','ABC'[room[a].argmax()]))
    first=dusk[day]+rng.randint(-12,22)
    a=origin+first+np.flatnonzero(room[first:].any(axis=1))[0]+rng.randint(0,3)
    if not present[a].any():
        a+=np.flatnonzero(present[a:].any(axis=1))[0]
    last=max(b for x,b,_ in spans if origin+960<=x<origin+1440)
    b=last-rng.randint(1,42)
    proposed.append((a,b,'light','ABC'[present[a].argmax()]))

# Only one physical unit per appliance. A busy charger or kettle is unavailable.
events=[]
until=dict.fromkeys(devices,-1)
for a,b,d,p in sorted(proposed):
    if a>=limit or a<=until[d]:
        continue
    assert present[a,ord(p)-65],(a,b,d,p,a%1440)
    events.append((a,d,1,p))
    until[d]=b
    if b<limit:
        events.append((b,d,0,''))
events.sort()
pd.DataFrame(plans,columns=['date','week','student_slot','planned_leave','actual_leave','student_return',
    'morning_kettle','home_trip_after_dinner','B_leave','C_wake']).to_csv(out/'scenario.csv',index=False)
pd.DataFrame([(stamp(t),d,state,p) for t,d,state,p in events],columns=[
    'timestamp','appliance','state','simulated_starter']).to_csv(out/'switch_events.csv',index=False)

# PIR is a simulated pulse stream with missed motion and occasional false triggers.
n=present.sum(axis=1)
chance=np.where(n==0,.0005,.085*n)
for a,b,_ in spans:
    chance[a:a+6]=.39
    chance[b-5:b]=.39
for t,_,_,_ in events:
    chance[t]=.66
pulses=np.flatnonzero(sensors.random(limit)<chance)
seconds=pulses*60+sensors.integers(1,60,len(pulses))
t=np.arange(0,limit,5)
seen=np.searchsorted(seconds,t*60,side='right')
counts=pd.array(np.diff(seen,prepend=0),dtype='Int64')
counts[0]=pd.NA
age=(t*60-np.r_[np.nan,seconds][seen])/60
time=start+pd.to_timedelta(t,unit='min')
frame=pd.DataFrame(dict(timestamp=[x.isoformat() for x in time],day_of_week=time.weekday,
    is_weekend=(time.weekday>=5).astype(int),ldr_dark=0,pir_count_5min=counts,minutes_since_motion=age.round(2)))
bounds=[56*1440,70*1440,limit]
boundary=np.select([t<bounds[0],t<bounds[1]],bounds[:2],default=limit)
labels={}
for d in devices:
    edges=np.array([m for m,name,_,_ in events if name==d])
    starts=edges[::2]
    state=edges.searchsorted(t,side='right')%2
    frame[d+'_current_state']=state
    y=pd.array((starts.searchsorted(t+60,'right')>starts.searchsorted(t,'right')).astype(int),dtype='Int64')
    y[(state==1)|(t+60>=boundary)]=pd.NA
    labels[d+'_start_next_60min']=y
ambient=(t%1440<np.array(dawn)[t//1440])|(t%1440>=np.array(dusk)[t//1440])
frame['ldr_dark']=(ambient & (frame.light_current_state==0)).astype(int)
for name,y in labels.items():
    frame[name]=y
frame['source']='synthetic_hostel_12w'
frame['split']=np.select([t<bounds[0],t<bounds[1]],['train','validation'],default='test')
frame.to_csv(out/'hostel_84days_5min.csv',index=False)
