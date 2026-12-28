#!/bin/bash
# bpads.sh TREE OUTPREFIX: buster-cc of TREE at four placements, as OUTPREFIX-pN (docs/commands/wavefront-timing.md)
set -e
T=$1; O=$2; cd $T
mapfile -d '' -t H < <(BUSTER_HOST_ARCH=vector BUSTER_TOOLCHAIN=path ./build.sh print-host-flags)
CCF=(-O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -Isrc)
L=(-static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start)
for n in 0 1056 2112 3168; do
 clang -DWF_PAD_BYTES=$n -c src/buster/tools/dev/pad.c -o $O-pad$n.o
 clang "${H[@]}" "${CCF[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$n -c src/buster/app/cc.c -o $O-c$n.o
 clang $O-pad$n.o $O-c$n.o -o $O-p$n "${L[@]}"
done
rm -f $O-pad*.o $O-c*.o
