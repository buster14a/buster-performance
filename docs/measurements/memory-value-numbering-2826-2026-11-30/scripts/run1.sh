#!/bin/bash
# The whole sequence: each step its own lock hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: forwarding policy that keeps Tier 1's folds (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
export MODES="t1:none mem:0 q1:1"
cd $D/src
$X timeout 1200 ./build.sh --config Release > $D/build.log 2>&1 || { echo "build failed"; exit 1; }
./build/compiler --version > /dev/null || { echo "no compiler"; exit 1; }
$X timeout 600 bash $D/progs-inner.sh > $D/progs.log 2>&1 || { echo "progs failed"; exit 1; }
for w in arithmetic calls tables strings closures; do
    $X timeout 300 bash $D/time-inner.sh $w 8 r1 >> $D/time.log 2>&1 || { echo "time $w failed"; exit 1; }
done
for k in 1 2 3 4; do
    $X timeout 400 bash $D/time-inner.sh sqlite 2 r$k >> $D/time.log 2>&1 || { echo "time sqlite $k failed"; exit 1; }
done
echo "run1 done"
