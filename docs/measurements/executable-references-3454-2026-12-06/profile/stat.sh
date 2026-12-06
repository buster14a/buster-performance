#!/bin/bash
# stat.sh OUT VARIANT...: perf stat of benchmark-executable --only shared --functions 180000 by each compiler-VARIANT
# on CPU 2, three runs each, and a profile of each. Run under the lock.
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
out=$1; shift
mkdir -p "$out"
work=/dev/shm/claude-fable-3454-reference
for r in 0 1 2; do
    for v in "$@"; do
        rm -rf "$work"; mkdir -p "$work"
        perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o "$out/stat-$v-$r.csv" taskset -c 2 ./compiler-$v benchmark-executable --only shared --functions 180000 --directory "$work" > "$out/stat-$v-$r.txt" 2>&1
    done
done
for v in "$@"; do
    rm -rf "$work"; mkdir -p "$work"
    perf record -q -e cycles:u -c 100003 -o "$out/$v.data" taskset -c 2 ./compiler-$v benchmark-executable --only shared --functions 180000 --directory "$work" > /dev/null 2>&1
    perf report -i "$out/$v.data" --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -30 > "$out/$v.report"
    perf annotate -i "$out/$v.data" --stdio -l executable_resolve 2>/dev/null > "$out/$v.annotate"
    rm -f "$out/$v.data"
done
rm -rf "$work"
echo done > "$out/done"
