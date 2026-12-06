#!/bin/bash
# prof4.sh OUT MODE FUNCTIONS VARIANT...: as prof.sh on 4 lanes (CPUs 2-5): perf stat (three runs) and a profile of
# benchmark-executable --only MODE --functions FUNCTIONS --lanes 4 by each compiler-VARIANT. Each run takes the host's
# lock by itself. PERIOD is the profile's sampling period in cycles (20011).
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
export EXCLUSIVE_OWNER=claude-fable-3454 EXCLUSIVE_TITLE='executable atom blocks' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3454
L=$HOME/buster-fast-bench/exclusive.sh
out=$1; mode=$2; functions=$3; shift 3
mkdir -p "$out"
work=/dev/shm/claude-fable-3454-atoms
for r in 0 1 2; do
    for v in "$@"; do
        rm -rf "$work"; mkdir -p "$work"
        $L perf stat -x, -e cycles:u,instructions:u,branch-misses:u -o "$out/stat-$v-$r.csv" taskset -c 2-5 ./compiler-$v benchmark-executable --only $mode --functions $functions --lanes 4 --directory "$work" > "$out/stat-$v-$r.txt" 2>&1
    done
done
for v in "$@"; do
    rm -rf "$work"; mkdir -p "$work"
    $L perf record -q -e cycles:u -c ${PERIOD:-20011} -o "$out/$v.data" taskset -c 2-5 ./compiler-$v benchmark-executable --only $mode --functions $functions --lanes 4 --directory "$work" > "$out/record-$v.txt" 2>&1
    perf report -i "$out/$v.data" --stdio --no-children 2>/dev/null | grep -v '^#' | grep -v '^$' | head -60 > "$out/$v.report"
    for f in executable_count executable_count_atoms executable_place; do
        perf annotate -i "$out/$v.data" --stdio $f 2>/dev/null > "$out/$v-$f.annotate"
    done
    rm -f "$out/$v.data"
done
rm -rf "$work"
echo done > "$out/done"
