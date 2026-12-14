#!/bin/bash
# time-inner.sh WORK RUNS TAG: time the given workload over every mode and pad. Runs under the lock.
set -euo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
OUT=$D/${OUT:-progs}
work=$1; runs=$2; tag=$3
cd $OUT
mkdir -p receipts copies
app=lua
args=("$D/inputs/lua/$work.lua")
if [[ $work == sqlite ]]; then
    app=sqlite
    args=(--shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 "$OUT/mix1.db")
fi
builds=()
for spec in $MODES; do
    mode=${spec%%:*}
    for pad in 0 16 32 48 64 80 96 112; do
        builds+=(--build "$mode" "$OUT/$app-$mode-$pad")
    done
done
(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > "receipts/$work-$tag.before"
taskset -c 2 "$D/src/build/compiler" time-runs --runs "$runs" --warmups 1 --directory "$OUT/copies" "${builds[@]}" --list "${args[@]}" > "receipts/$work-$tag.tmp" 2> "receipts/$work-$tag.log"
(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > "receipts/$work-$tag.after"
grep -q 'done, 0 failed processes' "receipts/$work-$tag.tmp"
mv "receipts/$work-$tag.tmp" "receipts/$work-$tag.txt"
echo "time $work $tag done"
