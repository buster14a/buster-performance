#!/usr/bin/env bash
# measure3.sh OUT LIST ROUNDS BUILD...: at each of eight placements the builds in order, then in reverse, one perf stat
# of LIST's run (m1's lists) each, pinned to CPU 2, each run its own hold of the lock.
set -uo pipefail
cd ~/buster-fast-bench/tape-claude-ky3spc
export EXCLUSIVE_OWNER=claude-tape-ky3spc EXCLUSIVE_TITLE="tape path compile speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
W=$PWD; OUT=$W/$1; LIST=$W/$2; ROUNDS=$3; shift 3
builds=("$@")
mkdir -p $OUT
for b in "${builds[@]}"; do ./runset $LIST $W/shifts-$b/compiler-0 1 || echo "warm-up $b failed"; done
for p in 0 528 1056 1584 2112 2640 3168 3696; do
  order=("${builds[@]}")
  for ((i = ${#builds[@]} - 1; i >= 0; i--)); do order+=("${builds[$i]}"); done
  declare -A seen=()
  for b in "${order[@]}"; do
    r=$(( ${seen[$b]:-0} + 1 )); seen[$b]=$r
    ~/buster-fast-bench/exclusive.sh perf stat -x, -e cycles:u,cycles:k,instructions:u -o $OUT/$p-$b.$r.stat taskset -c 2 ./runset $LIST $W/shifts-$b/compiler-$p $ROUNDS || echo "run $b $p failed"
  done
  unset seen
  echo "placement $p done"
done
for p in 0 528 1056 1584 2112 2640 3168 3696; do for b in "${builds[@]}"; do for r in 1 2; do
  grep -v '^#' $OUT/$p-$b.$r.stat | awk -F, -v p=$p -v b=$b -v r=$r 'NF > 3 {v[$3]=$1} END {printf "%s %s %s %d %d %d\n", p, b, r, v["cycles:u"], v["cycles:k"], v["instructions:u"]}'
done; done; done > $OUT/rows.txt
rm -f /dev/shm/tcky-measure.o
echo done
