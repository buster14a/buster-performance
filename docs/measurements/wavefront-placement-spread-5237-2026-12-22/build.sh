#!/usr/bin/env bash
# Builds one tree's buster-wf-cc at the eight pads of the standard sweep, and wf_bench. usage: build.sh TREE BIN
set -uo pipefail
tree=$1 bin=$2
export PATH=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin:$PATH
mkdir -p "$bin"; cd "$tree" || exit 1
clang --version | head -1
one() {
    n=$1
    clang -O3 -march=znver5 -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o "$bin/p$n.o" &&
    clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o "$bin/pad$n.o" &&
    clang -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$bin/pad$n.o" "$bin/p$n.o" -o "$bin/cc-p$n"
}
pids=()
for n in 0 528 1056 1584 2112 2640 3168 3696; do one $n & pids+=($!); done
clang -O2 -march=znver5 -Wall -Wextra -Werror -static tools/wavefront/wf_bench.c -o "$bin/wf_bench" -lm || exit 1
for p in "${pids[@]}"; do wait $p || exit 1; done
"$bin/wf_bench" --check-placements "$bin"/cc-p{0,528,1056,1584,2112,2640,3168,3696}
