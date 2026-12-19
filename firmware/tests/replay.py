"""Compare the live ESP32 feature builder with every frozen training opportunity."""
import csv
import subprocess
from datetime import datetime
from pathlib import Path
from tempfile import TemporaryDirectory

def rows(name):
    with Path('data/hostel', name + '.csv').open() as stream:
        return list(csv.DictReader(stream))

plans = {}
for day in rows('semester/scenario'):
    h, m = map(int, (day['planned_leave'] or '00:00').split(':'))
    plans[day['date']] = 60*h + m
expected = rows('events/opportunities')
times = {row['timestamp'] for row in expected}
commands = []
events = rows('events/events')
for i, event in enumerate(events):
    stamp = event['timestamp']
    t = int(datetime.fromisoformat(stamp).timestamp()) + 5*3600
    if event['appliance']:
        code = ['light','charger','kettle'].index(event['appliance'])
        commands.append(f'{t} {code} 0')
    elif event['event_type'] == 'motion_pulse':
        commands.append(f'{t} 3 0')
    elif event['source'] == 'ldr':
        commands.append(f"{t} 4 {event['value']}")
    if stamp in times and (i+1 == len(events) or events[i+1]['timestamp'] != stamp):
        commands.append(f'{t} 5 {plans[stamp[:10]]}')
with TemporaryDirectory() as tmp:
    exe = tmp + '/replay'
    subprocess.run(['g++','-std=c++17','firmware/tests/replay.cpp','-o',exe], check=True)
    result = subprocess.check_output([exe], input='\n'.join(commands), text=True)
features = list(expected[0])[8:36]
for row, line in zip(expected, result.splitlines(), strict=True):
    for name, value in zip(features, line.split(), strict=True):
        assert abs(float(row[name])-float(value)) < 1e-6, (row['timestamp'],name,row[name],value)
print(f'PASS {len(expected)} opportunities × {len(features)} features')
