#!/bin/bash
# Programs by --tier1, +memory and +memory with shared extensions (policy 64), 8 placements each, then their times.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: forwarded loads' extensions shared (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
export MODES="t1:none mem:0 s64:64" COMPILER_DIR=src2 OUT=progs2
$X timeout 600 bash $D/progs-inner.sh > $D/progs2.log 2>&1 || { echo "progs failed"; exit 1; }
for w in arithmetic calls tables strings closures; do
    $X timeout 300 bash $D/time-inner.sh $w 8 r1 >> $D/time2.log 2>&1 || { echo "time $w failed"; exit 1; }
done
for k in 1 2 3 4; do
    $X timeout 400 bash $D/time-inner.sh sqlite 2 r$k >> $D/time2.log 2>&1 || { echo "time sqlite $k failed"; exit 1; }
done
echo "run4 done"
