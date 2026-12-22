#!/bin/bash
SP=$SCRATCH; export C=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang O=$SP/pads; mkdir -p $O
export F="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
one() { A=$1; T=$2; n=$3; $C -O3 $F -fno-strict-aliasing -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -I$T/src -c $T/tools/wavefront/wf_cc.c -o $O/$A-p$n.o && $C -DWF_PAD_BYTES=$n -c $T/tools/wavefront/wf_pad.c -o $O/$A-pad$n.o && $C -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $O/$A-pad$n.o $O/$A-p$n.o -o $O/$A-cc-p$n && rm $O/$A-p$n.o $O/$A-pad$n.o; }
export -f one
for n in 0 528 1056 1584 2112 2640 3168 3696; do echo "base $SP/basetree $n"; echo "head $HEAD_TREE $n"; done | xargs -P 3 -L1 bash -c 'one $0 $1 $2'
ls $O | wc -l; echo sweep done
