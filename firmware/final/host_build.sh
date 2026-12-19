#!/bin/bash
set -euo pipefail
export LIB="$PWD/.pio/libdeps/dashboard/Chirale_TensorFLowLite/src"
export OUT=${OUT:-/tmp/c1-host}
mkdir -p "$OUT"
(
cd "$LIB"
find tensorflow/lite -name '*.cpp' | grep -Ev 'experimental|micro/(kernels/|system_setup|micro_time|test|mock|fake|all_ops)' > "$OUT/files"
for k in kernel_util fully_connected_common cmsis_nn/fully_connected logistic logistic_common; do echo tensorflow/lite/micro/kernels/$k.cpp; done >> "$OUT/files"
find third_party/cmsis_nn/Source -name '*.c' >> "$OUT/files"
xargs -a "$OUT/files" -P3 -n1 bash -c '
obj="$OUT/${0//\//_}.o"
if [[ ! -f "$obj" || "$0" -nt "$obj" ]]; then
 if [[ "$0" == *.cpp ]]; then cc="g++ -std=c++17"; else cc=gcc; fi
 if [[ "$0" == *cmsis_nn/fully_connected.cpp ]]; then cc="$cc -DARDUINO"; fi
 $cc -I. -O1 -ffunction-sections -fdata-sections -c "$0" -o "$obj"
fi'
)
g++ -I"$LIB" -std=c++17 -O2 -Wl,--gc-sections firmware/final/host.cpp "$OUT"/*.o -o "$OUT/test"
"$OUT/test"
g++ -Ifirmware/tests/mock -I"$LIB" -std=c++17 -O2 -Wl,--gc-sections firmware/tests/mock/manual.cpp "$OUT"/*.o -o "$OUT/manual"
"$OUT/manual"
