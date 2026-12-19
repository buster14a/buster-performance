#!/usr/bin/env bash
# Run under exclusive.sh on benchpress: base vs head buster-wf-cc (#5437).
set -eu
W=~/buster-fast-bench/5437-agy
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
LUA=~/buster-fast-bench/census-5321-5287/corpora/lua-5.4.8/src
CL=~/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
for v in base head; do
    (cd $W/$v && mkdir -p build && $CL -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o build/buster-wf-cc)
done
O=/dev/shm/p5437
rm -rf $O; mkdir -p $O/base $O/head
SQ=$CORP/sqlite
for v in base head; do
    $W/$v/build/buster-wf-cc -c -w -I$SQ $SQ/sqlite3.c -o $O/$v/sqlite3.o
    $W/$v/build/buster-wf-cc -c -w -I$SQ $SQ/shell.c -o $O/$v/shell.o
    for f in $LUA/*.c; do
        $W/$v/build/buster-wf-cc -c -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX $f -o $O/$v/lua_$(basename $f .c).o
    done
done
diffs=0
n=0
for f in $O/base/*.o; do
    n=$((n + 1))
    cmp -s $f $O/head/$(basename $f) || { echo "DIFF $(basename $f)"; diffs=$((diffs + 1)); }
done
echo "objects: $diffs of $n differ"
for v in base head; do
    echo "== $v wf_eval_expr size: $(nm -S --size-sort $W/$v/build/buster-wf-cc | grep -E ' wf_eval_expr$' || true)"
done
for round in 1 2 3 4 5; do
    for v in base head; do
        echo "== $v round $round"
        taskset -c 2 perf stat -x, -r 31 -e instructions:u,cycles:u,branch-misses:u $W/$v/build/buster-wf-cc -c -w -I$SQ $SQ/sqlite3.c -o $O/x.o 2>&1 | cut -d, -f1,3,4
        taskset -c 2 perf stat -x, -r 31 -e instructions:u,cycles:u $W/$v/build/buster-wf-cc -c -w -I$SQ $SQ/shell.c -o $O/y.o 2>&1 | cut -d, -f1,3 | sed s/^/shell:/
    done
done
