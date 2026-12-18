#!/bin/sh
# Runs on benchpress, detached, after run.sh. The head's benchmark unit (executable_benchmark.c) linked again 0, 16, 32
# and 48 bytes later (./build.sh shifts), then the kernels' and the unwind tables' rows of each placement, three rounds,
# each run under its own hold of the lock: do the rows that read slower in the head follow the unit's placement?
set -u
export EXCLUSIVE_OWNER=claude-5383
export EXCLUSIVE_TITLE='Cleanup #5383: encoder trimmed, placements of the benchmark unit'
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5383
X=$HOME/buster-fast-bench/exclusive.sh
W=$HOME/buster-fast-bench/cleanup-5383c
cd $W/head || exit 1
mkdir -p $W/out2 $W/shifts
timeout -k 5 900 $X ./build.sh shifts --config Release $W/shifts executable_benchmark.c 0 16 32 48 > $W/out2/build.shifts.txt 2>&1
echo "shifts exit $?" >> $W/out2/status.txt
ls -l $W/shifts >> $W/out2/status.txt
for round in 1 2 3; do
    for shift in 0 16 32 48; do
        for only in kernels unwind; do
            timeout -k 5 600 $X $W/shifts/compiler-$shift benchmark-executable --only $only > $W/out2/$only.$shift.$round.txt 2> $W/out2/$only.$shift.$round.err
            echo "$only $shift $round exit $?" >> $W/out2/status.txt
        done
    done
done
echo DONE >> $W/out2/status.txt
