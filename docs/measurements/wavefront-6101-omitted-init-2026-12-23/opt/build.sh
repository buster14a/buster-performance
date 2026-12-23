#!/bin/bash
# build.sh LABEL TREE PAD : wf_opt_cc.c object once per hot pad, linked behind wf_pad.o (S: a scratch directory)
S=${S:?a scratch directory}
L=$1; T=$2; n=$3
C=~/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang; cd $T
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags 2>/dev/null)
$C -O3 "${zen5[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -DBUSTER_WF_HOT_PAD_BYTES=$n -Isrc -c tools/wavefront/wf_opt_cc.c -o $S/z/o$L-$n.o &&
$C -O3 "${zen5[@]}" -DWF_PAD_BYTES=$n -c tools/wavefront/wf_pad.c -o $S/z/o$L-pad$n.o &&
$C -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start $S/z/o$L-pad$n.o $S/z/o$L-$n.o -o $S/z/o$L-p$n; echo $L $n rc $? ${#zen5[@]} flags
