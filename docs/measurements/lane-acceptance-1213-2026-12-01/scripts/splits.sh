#!/usr/bin/env bash
# splits.sh BUILD...: sqlite3.c's compile by each build, three times, with /proc/vmstat's huge page counters around
# it; then once under strace of its madvise, munmap and mprotect calls, summed by call and advice.
set -u
unset CPATH C_INCLUDE_PATH
export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C
D=$HOME/buster-fast-bench/1213-claude
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
w=/dev/shm/1213-claude/splits
mkdir -p $w
cd $w
keys='thp_fault_alloc|thp_fault_fallback|thp_split_pmd|thp_deferred_split_page|thp_split_page|thp_zero_page_alloc|pgfault'
snap() { grep -E "^($keys) " /proc/vmstat | sort; }
for v in "$@"; do
    envs=(X=1)
    case $v in w-advised) envs=(BUSTER_TEST_HUGE_ADVICE=1) ;; w-nowatch) envs=(BUSTER_TEST_HUGE_WATCH=0) ;; esac
    run=(env "${envs[@]}" taskset -c 2 $D/bin/w --lanes 1 -c --predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c)
    for i in 1 2 3; do
        snap > a; "${run[@]}" > /dev/null 2>&1; snap > b
        echo "$v run $i: $(join a b | awk '{ printf "%s=%d ", $1, $3 - $2 }')"
    done
    strace -f -e trace=madvise,munmap,mprotect,mmap -o $w/$v.st "${run[@]}" > /dev/null 2>&1
    echo "$v calls: $(sed -E 's/^[0-9]+ +//' $w/$v.st | awk -F'[(,]' '/^madvise/ { k = "madvise" $4 } /^munmap/ { k = "munmap" } /^mprotect/ { k = "mprotect" $4 } /^mmap/ { k = "mmap" } { c[k]++; s[k] += $3 } END { for (k in c) printf "[%s %d %.0fMB] ", k, c[k], s[k] / 1048576 }')"
done
rm -rf $w
