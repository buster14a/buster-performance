#!/usr/bin/env bash
export EXCLUSIVE_OWNER=claude-6043 EXCLUSIVE_TITLE="Wavefront: over-aligned results in memory (#6043)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/6043
cd ~/buster-fast-bench/6043-claude; X=~/buster-fast-bench/exclusive.sh
$X bash scripts/build.sh > build.log 2>&1; echo "build exit $?" >> queue.log
for p in 0 528 1056 1584 2112 2640 3168 3696; do $X timeout 110 bash scripts/pair.sh $p > pair-$p.log 2>&1; echo "pair $p exit $?" >> queue.log; done
$X timeout 110 bash scripts/counts.sh > counts.log 2>&1; echo "counts exit $?" >> queue.log
echo DONE >> queue.log
