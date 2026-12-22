#!/bin/bash
# counters5842.sh ROUNDS REPEATS INPUT...: one hold. perf stat of main's and #4871's one-lane default links on CPU 2,
# alternating, over a warm output; then three --time reports each (results/counters).
D=$HOME/buster-fast-bench/5842-claude
cd $D || exit 2
mkdir -p results/counters
rounds=$1; repeats=$2; shift 2
for input in "$@"; do
    mkdir -p /dev/shm/5842-claude/$input; : > results/counters/$input.csv; : > results/counters/$input.time.txt
    for ((r = 0; r < rounds; r++)); do for c in a b; do for b in p4871 main; do
        IFS=$'\t' read -r -a f < <(grep -P "^${b}_1t\t" lists/$input.h1.list)
        f[3]=$D/bin/$b-$c
        [ $r = 0 ] && "${f[@]:3}" > /dev/null 2>&1
        taskset -c 2 perf stat -x, -r $repeats -e instructions:u,instructions:k,cycles:u,cycles:k,page-faults,branch-misses:u,duration_time -o results/counters/tmp "${f[@]:3}" > /dev/null 2>&1 || echo "$input $b-$c failed"
        sed "/^#/d;/^$/d;s/^/$b,$c,$r,/" results/counters/tmp >> results/counters/$input.csv
        [ $c = a ] && { echo "== $b round $r"; taskset -c 2 "${f[@]:3}" --time 2>&1 | grep -v warning; } >> results/counters/$input.time.txt
    done; done; done
    rm -rf /dev/shm/5842-claude/$input
done
rm -f results/counters/tmp
