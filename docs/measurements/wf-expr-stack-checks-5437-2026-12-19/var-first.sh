#!/usr/bin/env bash
set -eu
W=~/buster-fast-bench/5437-agy
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
SQ=$CORP/sqlite
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
for v in v1_nounary v2_nosc; do
    (cd $W/var/$v.d && mkdir -p build && $CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc)
done
for b in $W/base/build/buster-wf-cc $W/head/build/buster-wf-cc $W/var/v1_nounary.d/build/buster-wf-cc $W/var/v2_nosc.d/build/buster-wf-cc; do
    echo "== $b $(nm -S $b | grep -E ' wf_eval_expr$' | cut -d' ' -f2)"
    taskset -c 2 perf stat -x, -r 21 -e instructions:u,cycles:u $b -c -w -I$SQ $SQ/sqlite3.c -o /dev/shm/x5437.o 2>&1 | cut -d, -f1,3
done
