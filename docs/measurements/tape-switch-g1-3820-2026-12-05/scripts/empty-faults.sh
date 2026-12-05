#!/bin/bash
# buster#3820 G1 (2026-12-05): where an empty unit's compile takes its page faults and cycles, by the direct path and by
# the tape path with all four of small-probe.patch's switches (BUSTER_PROBE_SMALL=15): perf record of every page fault
# (the sample's address is the instruction that took it) and of cycles, over 200 empty compiles each through runlist
# on CPU 2. Each record holds the lock on its own; the reports are read after it.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/empty-faults
B=$T/small-tree/build/compiler
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: an empty unit's page faults by each path" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R $T/fault-objects
for i in $(seq 1 200); do echo "$B -c $W/empty.c -o empty.o"; done > $R/direct.list
for i in $(seq 1 200); do echo "$B --tape -c $W/empty.c -o empty.o"; done > $R/tape.list
for v in direct tape; do
    for event in page-faults cycles; do
        period=1; [ $event = cycles ] && period=20000
        BUSTER_PROBE_SMALL=15 $LOCK timeout -k 5 120 taskset -c 2 perf record -q -e $event -c $period -o $T/faults-$v-$event.data \
            $W/runlist -C $T/fault-objects -s $R/$v.$event.status $R/$v.list > /dev/null 2> $R/$v.$event.log
    done
done
for v in direct tape; do
    for event in page-faults cycles; do
        perf report -q -i $T/faults-$v-$event.data --sort dso,sym -n --stdio 2> /dev/null | head -120 > $R/$v.$event.top
    done
done
echo empty-faults-done
