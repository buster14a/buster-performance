#!/bin/bash
# stat.sh OUT VARIANT...: perf stat of benchmark-unwind --writer --functions 64 (the plain shape) by each
# compiler-VARIANT on CPU 2, three runs each: cycles, instructions and the store-to-load forwards. Run under the lock.
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
out=$1; shift
mkdir -p "$out"
for r in 0 1 2; do
    for v in "$@"; do
        perf stat -x, -e cycles:u,instructions:u,ls_stlf:u,bp_redirects.resync:u -o "$out/stat-$v-$r.csv" taskset -c 2 ./compiler-$v benchmark-unwind --writer --functions 64 > "$out/stat-$v-$r.txt" 2>&1
    done
done
echo done > "$out/done"
