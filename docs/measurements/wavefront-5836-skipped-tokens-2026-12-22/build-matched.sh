#!/bin/bash
# pads.sh TREE NAME PADS... : production drivers at pads
tree=$1 name=$2; shift 2; S=/tmp/claude-0/s/908765590577/scratchpad; cd $tree; export BUSTER_TOOLCHAIN=path
mapfile -d '' -t z < <(BUSTER_HOST_ARCH=znver5 /home/user/buster/build.sh print-host-flags)
for n in "$@"; do
 clang -O3 "${z[@]}" -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -DWARM_PAD=3264 -Isrc -c tools/wavefront/wf_cc.c -o $S/ab/$name-p$n.o &&
 clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $S/ab/$name-pad$n.o &&
 clang -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $S/ab/$name-pad$n.o $S/ab/$name-p$n.o -o $S/ab/$name-cc-p$n && echo built $name $n
done
