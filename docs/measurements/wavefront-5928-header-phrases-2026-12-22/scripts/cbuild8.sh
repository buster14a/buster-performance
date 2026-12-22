#!/usr/bin/env bash
# container side: cbuild8.sh TREE ARM "PADS": the guide's placement sweep (docs/commands/wavefront.md, "Code placement"): one driver a pad, hot sections and ordinary text shifted together, with CI's clang, into bolt/bin-ARM_PAD.
T=$1; A=$2; C=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; cd /home/user/buster/build/ceiling || exit 1; [ -x "$C" ] || { echo "no clang at $C"; exit 1; }
one() {
  n=$1; o="bolt/bin-${A}_$n"; mkdir -p "$o"
  "$C" -O3 -march=znver5 -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -DBUSTER_WF_HOT_PAD_BYTES="$n" -I"$T/src" -c "$T/tools/wavefront/wf_cc.c" -o "$o/cc.o" &&
  "$C" -DWF_PAD_BYTES="$n" -c "$T/tools/wavefront/wf_pad.c" -o "$o/pad.o" &&
  "$C" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start "$o/pad.o" "$o/cc.o" -o "$o/buster-wf-cc" && rm -f "$o/cc.o" "$o/pad.o"
}
export -f one; export T A C
printf '%s\n' $3 | xargs -P 4 -I{} bash -c 'one {}' || exit 1
echo "$A: $(ls -d bolt/bin-${A}_*/buster-wf-cc | wc -l) drivers"
