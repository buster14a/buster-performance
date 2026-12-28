#!/bin/bash
# mkcc.sh TREE OUT [extra flags]
tree=$1; out=$2; shift 2
cd "$tree" || exit 1
mapfile -d '' -t zen5 < <(BUSTER_HOST_ARCH=znver5 ./build.sh print-host-flags)
clang "${zen5[@]}" -O3 -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -mllvm -enable-ipra -mllvm -phi-node-folding-threshold=8 -mllvm -two-entry-phi-node-folding-threshold=16 -mllvm -enable-ext-tsp-block-placement -mllvm -inline-threshold=100 -fno-pie -Isrc src/buster/app/cc.c "$@" -o "$out" -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start
