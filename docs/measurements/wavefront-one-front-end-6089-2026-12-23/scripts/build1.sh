#!/bin/bash
# build1.sh TREE OUT SOURCE [-IDIR...]: one driver at -O1, for correctness only
set -e
zen5=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
tree=$1; out=$2; src=$3; shift 3
cd "$tree"; clang "$@" -O1 "${zen5[@]}" -fno-strict-aliasing -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc "$src" -o "$out"
