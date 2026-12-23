#!/bin/bash
# build.sh TREE OUT PAD [-IDIR]: buster-wf-opt with the Release flags of #5520's record, at a placement
set -e
zen5=(-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5)
tree=$1; out=$2; pad=$3; shift 3
cd "$tree"; clang -c -O2 -DWF_PAD_BYTES=$pad tools/wavefront/wf_pad.c -o "$out.pad.o"
clang "$@" -O3 "${zen5[@]}" -DBUSTER_WF_HOT_PAD_BYTES=$pad -fno-strict-aliasing -mllvm -enable-ipra -fno-pie -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc "$out.pad.o" tools/wavefront/wf_opt_cc.c -o "$out"
