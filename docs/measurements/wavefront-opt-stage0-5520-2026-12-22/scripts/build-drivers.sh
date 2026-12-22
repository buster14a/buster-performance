#!/bin/bash
# build-drivers.sh TREE OUT: the two drivers from a buster checkout, with link maps
set -e
zen5=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
f=(-O3 "${zen5[@]}" -fno-strict-aliasing -Wall -Wextra -Werror -mllvm -enable-ipra -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc)
cd "$1"; clang "${f[@]}" tools/wavefront/wf_opt_cc.c -o "$2/wf-opt" -Wl,-Map="$2/wf-opt.map"; clang "${f[@]}" tools/wavefront/wf_cc.c -o "$2/wf-cc" -Wl,-Map="$2/wf-cc.map"
