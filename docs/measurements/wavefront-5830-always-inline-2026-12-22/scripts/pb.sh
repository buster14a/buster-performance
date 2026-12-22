#!/bin/bash
S=/tmp/claude-0/s/634105549498/scratchpad; a=$1; n=$2; T=$S/$([ $a = main ] && echo A || echo B); cd $T
Z="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
clang $Z $(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags) -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_cc.c -o $S/z/$a-$n.o && clang -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $S/z/$a-pad$n.o && clang $S/z/$a-pad$n.o $S/z/$a-$n.o -o $S/z/$a-p$n $(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags); echo "$a $n $?"
