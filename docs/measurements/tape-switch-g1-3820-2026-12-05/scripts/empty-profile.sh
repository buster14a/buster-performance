#!/bin/bash
# buster#3820 G1 (2026-12-05): where an empty unit's compile goes, by each path. perf record (user and kernel cycles)
# over 500 empty compiles through runlist on CPU 2, the G1 binary (c84011a1): the direct path's -c and the tape path's
# --tape -c. Each path's record holds the lock on its own; the reports are read after it.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/empty-profile
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: an empty unit's profile by each path" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R $T/profile-objects
for path in direct tape; do
    $LOCK timeout -k 5 120 taskset -c 2 perf record -q -e cycles -c 20000 -o $T/empty-$path.data \
        $W/runlist -C $T/profile-objects -s $R/$path.status $W/lists/empty.$path > /dev/null 2> $R/$path.record.log
done
for path in direct tape; do
    perf report -q -i $T/empty-$path.data --sort dso --stdio 2> /dev/null | head -20 > $R/$path.dso.top
    perf report -q -i $T/empty-$path.data --sort dso,sym --stdio 2> /dev/null | head -80 > $R/$path.sym.top
done
echo empty-profile-done
