#!/bin/bash
# time.sh WORK RUNS TAG: time-runs over both modes' 8 pads. Runs under the lock.
set -euo pipefail
D=$HOME/buster-fast-bench/2826-claude-f6fq0o
OUT=$D/progs
work=$1; runs=$2; tag=$3
cd $OUT
mkdir -p receipts copies
if [[ $work == sqlite ]]; then
    app=sqlite
    args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$OUT/mix1.db")
else
    app=lua
    args=("$D/inputs/lua/$work.lua")
fi
builds=()
for mode in t1 mem; do
    for pad in 0 16 32 48 64 80 96 112; do
        builds+=(--build "$mode-$pad" "$OUT/$app-$mode-$pad")
    done
done
(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > "receipts/$work-$tag.before"
taskset -c 2 "$D/z-knob2" time-runs --runs "$runs" --warmups 1 --directory "$OUT/copies" "${builds[@]}" --list "${args[@]}" > "receipts/$work-$tag.tmp" 2> "receipts/$work-$tag.log"
(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > "receipts/$work-$tag.after"
grep -q 'done, 0 failed processes' "receipts/$work-$tag.tmp"
mv "receipts/$work-$tag.tmp" "receipts/$work-$tag.txt"
echo "time $work $tag done"
