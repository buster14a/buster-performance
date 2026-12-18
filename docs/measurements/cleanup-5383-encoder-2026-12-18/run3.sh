#!/bin/sh
# Runs on benchpress, detached, after run2.sh. The unwind tables' rows alone (benchmark-executable --only unwind) of the
# base and of the head, six rounds, the order of the arms alternating, each run under its own hold of the lock: does
# each build have both of the two modes the placements showed?
set -u
export EXCLUSIVE_OWNER=claude-5383
export EXCLUSIVE_TITLE='Cleanup #5383: encoder trimmed, unwind rows of both builds'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5383
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5383c
cd $W || exit 1
mkdir -p $W/out3
for round in 1 2 3 4 5 6; do
    if [ $((round % 2)) = 1 ]; then order="base head"; else order="head base"; fi
    for arm in $order; do
        timeout -k 5 600 $X $W/$arm/build/compiler benchmark-executable --only unwind > $W/out3/unwind.$arm.$round.txt 2> $W/out3/unwind.$arm.$round.err
        echo "unwind $arm $round exit $?" >> $W/out3/status.txt
    done
done
echo DONE >> $W/out3/status.txt
