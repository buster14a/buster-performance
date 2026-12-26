#!/bin/bash
set -euo pipefail
out=$PWD
arm=$1
cd "$2"
sed '/^static bool b1_read_whole_file/i #include "pmu.inc"' tools/wavefront/wf_opt_b1_test.c > "$out/$arm.c"
clang -std=c17 -O3 -march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -Wno-unused-function -Isrc -Itools/wavefront -c "$out/$arm.c" -o "$out/$arm.o"
for pad in 0 512 1024; do
    clang -std=c17 -O3 -DWF_PAD_BYTES=$pad -c tools/wavefront/wf_pad.c -o "$out/$arm.p$pad.o"
    clang -fuse-ld=lld -no-pie "$out/$arm.p$pad.o" "$out/$arm.o" -lm -o "$out/$arm-$pad"
    nm -S --size-sort "$out/$arm-$pad" | grep -E 'wf_b1_sink_|wf_structure_tile|measured_build|wf_sink_address_in_block'
    sha256sum "$out/$arm-$pad"
done
