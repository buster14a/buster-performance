#!/bin/bash
# vb.sh T C PAD
S=/tmp/claude-0/s/634105549498/scratchpad; d=$S/sw/v$1-$2; o=$S/z/v$1-$2-$3
( flock 9; [ -d $d ] || { mkdir -p $d; cp -r $S/int/src $S/int/tools $d/; sed -i "s/#define BUSTER_WF_AI_MAX_TOKENS .*/#define BUSTER_WF_AI_MAX_TOKENS $1u/; s/#define BUSTER_WF_AI_MAX_CALL_TOKENS .*/#define BUSTER_WF_AI_MAX_CALL_TOKENS $2u/" $d/src/buster/compiler/c_wavefront_always_inline.c; } ) 9> $S/sw/lock-$1-$2
cd $d; Z="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
clang $Z $(sed -n 's/^buster-wf-cc compile //p' tools/wavefront/drivers.flags) -DBUSTER_WF_HOT_PAD_BYTES=$3 -Isrc -c tools/wavefront/wf_cc.c -o $o.o && clang -DWF_PAD_BYTES=$3 -c tools/wavefront/wf_pad.c -o $o-pad.o && clang $o-pad.o $o.o -o $o $(sed -n 's/^buster-wf-cc link //p' tools/wavefront/drivers.flags); echo "$o $?"
