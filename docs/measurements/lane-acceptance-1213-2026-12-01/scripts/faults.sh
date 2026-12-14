#!/usr/bin/env bash
# faults.sh OUT BUILD...: sqlite3.c's compile by each build under `perf record -e page-faults -c 1 -d` (every fault,
# with its address); each build's faults by function, and by the 2 MB of address they fall in, to OUT.
set -u
D=$HOME/buster-fast-bench/1213-claude
out=$1; shift
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
w=/dev/shm/1213-claude/faults
mkdir -p $w "$out"
cd $w
for v in "$@"; do
    exe=$D/bin/w
    envs=(X=1)
    case $v in w-advised) envs=(BUSTER_TEST_HUGE_ADVICE=1) ;; w-nowatch) envs=(BUSTER_TEST_HUGE_WATCH=0) ;; esac
    env "${envs[@]}" perf record -q -e page-faults -c 1 -d -o $w/$v.data -- taskset -c 2 $exe --lanes 1 -c --predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c > /dev/null 2>&1
    perf report -i $w/$v.data --stdio --no-children --sort sym -F overhead,sample,sym 2> /dev/null | grep -v '^#' | grep -v '^$' | head -25 > "$out/faults-$v-by-sym.txt"
    perf script -i $w/$v.data -F addr 2> /dev/null | awk '{ a = strtonum("0x" $1); printf "%x\n", int(a / 2097152) * 2097152 }' | sort | uniq -c | sort -rn > "$out/faults-$v-by-2mb.txt"
    echo "$v faults $(perf script -i $w/$v.data -F addr 2> /dev/null | wc -l) distinct-2MB $(wc -l < "$out/faults-$v-by-2mb.txt")"
done
rm -rf $w
