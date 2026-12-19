#!/usr/bin/env bash
# From repository root, use the hostel native runtime and simulated Arduino peripherals.
set -euo pipefail
export OUT=${OUT:-/tmp/c1-host}
bash firmware/final/host_build.sh
mock=$(mktemp -d)
# Extend existing mock declarations only for this compilation.
sed '/struct Device{/a\ void restart(){} unsigned getEfuseMac(){return 1;}' firmware/tests/mock/Arduino.h >"$mock/Arduino.h"
sed '/struct Preferences {/a\ void end(){} String getString(const char*,const char*){return "";} void getString(const char*,char*,int){} void putString(const char*,char*){}' firmware/tests/mock/Preferences.h >"$mock/Preferences.h"
g++ -I. -I"$mock" -Ifirmware/tests/mock -I.pio/libdeps/dashboard/Chirale_TensorFLowLite/src -std=c++17 -O2 -Wl,--gc-sections firmware/tests/mock/test.cpp "$OUT"/*.o -o "$mock/check"
"$mock/check" >"$mock/status"
python - "$mock/status" <<'PY'
import sys,json
with open(sys.argv[1]) as f:
    j=json.load(f)
assert j['storage']==1 and j['ramLimit']==48 and j['pendingBytes']==0
assert 0<j['currentBytes']<=j['flashUsed']<j['flashTotal']
assert len(j['devices'])==3 and len(j['events'])==48
assert all(len(e.split(','))==14 for e in j['events'])
print('PASS dashboard handlers under mocks, latest event',j['events'][0])
PY
