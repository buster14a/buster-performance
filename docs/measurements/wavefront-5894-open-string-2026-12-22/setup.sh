#!/usr/bin/bash
# #5894: main and head drivers at five placements (hot sections and ordinary .text both shifted).
set -eu
cd "$(dirname "$0")"; C=$(ls -d ~/.cache/buster/benchpress-clang/*/ | head -1); CL=$(find -L "$C" -name clang -path '*bin*' | head -1); "$CL" --version | head -1
T="-O3 -march=znver5 -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie"
one() { t=$1; n=$2
  "$CL" $T -DBUSTER_WF_HOT_PAD_BYTES=$n -I$t/src -c $t/tools/wavefront/wf_cc.c -o $t-$n.o
  "$CL" -O2 -fno-pie -DWF_PAD_BYTES=$n -c $t/tools/wavefront/wf_pad.c -o $t-pad$n.o
  "$CL" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $t-pad$n.o $t-$n.o -o $t-$n; }
for t in main head; do for n in 0 16 32 48 1040; do one $t $n & done; done; wait
"$CL" -O2 main/tools/wavefront/wf_bench.c -o wf_bench -lm
for t in main head; do ./wf_bench --check-placements $t-0 $t-16 $t-32 $t-48 $t-1040; done
sha256sum main-[0-9] main-[0-9]*[0-9] head-[0-9]* | grep -v '\.o' | sort -u > hashes.txt
