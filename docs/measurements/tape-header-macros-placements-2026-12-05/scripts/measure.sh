#!/usr/bin/env bash
# measure.sh OUT LIST ROUNDS BUILD...: at each of eight placements the builds in order, then in reverse, one perf stat
# of LIST's run each (runset: every line of LIST, ROUNDS times, one process a compile), pinned to CPU 2, each run its
# own hold of the lock, with /proc/loadavg and the busiest processes before and after it. Every build's placements run
# the list once first, uncounted, each its own hold too.
set -uo pipefail
cd ~/buster-fast-bench/4037-claude-nbbocz
export EXCLUSIVE_OWNER=claude-nbbocz EXCLUSIVE_TITLE="more measurements for #4037 and #4038" EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/4037
W=$PWD; OUT=$W/$1; LIST=$W/$2; ROUNDS=$3; shift 3
builds=("$@")
places=(0 528 1056 1584 2112 2640 3168 3696)
mkdir -p $OUT
cp $LIST $OUT/list.txt
host='{ echo "== $(date -u +%FT%T) $0"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }'
for b in "${builds[@]}"; do for p in "${places[@]}"; do
  ~/buster-fast-bench/exclusive.sh taskset -c 2 ./runset $LIST $W/shifts-$b/compiler-$p 1 2>> $OUT/warmup.txt || echo "warm-up $b $p failed"
done; done
for p in "${places[@]}"; do
  order=("${builds[@]}")
  for ((i = ${#builds[@]} - 1; i >= 0; i--)); do order+=("${builds[$i]}"); done
  declare -A seen=()
  for b in "${order[@]}"; do
    r=$(( ${seen[$b]:-0} + 1 )); seen[$b]=$r
    ~/buster-fast-bench/exclusive.sh bash -c "$host"' >> '$OUT/host.txt' 2>&1; taskset -c 2 perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u -o '$OUT/$p-$b.$r.stat' ./runset '$LIST' '$W/shifts-$b/compiler-$p' '$ROUNDS' 2> '$OUT/$p-$b.$r.time'; s=$?; '"$host"' >> '$OUT/host.txt' 2>&1; exit $s' after-$p-$b-$r 2>> $OUT/exclusive.txt || echo "run $b $p failed"
  done
  unset seen
  echo "placement $p done"
done
for p in "${places[@]}"; do for b in "${builds[@]}"; do for r in 1 2; do
  t=$(awk '/elapsed_ns/ {print $2}' $OUT/$p-$b.$r.time)
  grep -v '^#' $OUT/$p-$b.$r.stat | awk -F, -v p=$p -v b=$b -v r=$r -v t=$t 'NF > 3 {v[$3]=$1} END {printf "%s %s %s %d %d %d %d %d\n", p, b, r, v["cycles:u"], v["cycles:k"], v["instructions:u"], v["branch-misses:u"], t}'
done; done; done > $OUT/rows.txt
rm -f /dev/shm/c4037-measure.o
echo done
