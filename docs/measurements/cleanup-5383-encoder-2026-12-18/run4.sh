#!/bin/sh
# Runs on benchpress, detached, after run3.sh. The unwind tables' rows alone of the base and of the head with address
# randomization off (setarch -R), four rounds, the order of the arms alternating, each run under its own hold of the
# lock: do the head's two modes come from where a run's addresses land?
set -u
export EXCLUSIVE_OWNER=claude-5383
export EXCLUSIVE_TITLE='Cleanup #5383: encoder trimmed, unwind rows without address randomization'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5383
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5383c
cd $W || exit 1
mkdir -p $W/out4
for round in 1 2 3 4; do
    if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
    for arm in $order; do
        timeout -k 5 600 $X setarch x86_64 -R $W/$arm/build/compiler benchmark-executable --only unwind > $W/out4/unwind.$arm.$round.txt 2> $W/out4/unwind.$arm.$round.err
        echo "unwind $arm $round exit $?" >> $W/out4/status.txt
    done
done
echo DONE >> $W/out4/status.txt
