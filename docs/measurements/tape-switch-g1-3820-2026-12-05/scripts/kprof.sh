#!/bin/bash
# buster#3820 G1 (2026-12-05): where the empty unit kernel cycles go, the direct path (c84011a1 -c) against the
# small-unit change: perf record of 500 empty compiles each, kernel and user, two rounds, each holding the lock.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/switch-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: the empty unit kernel profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
prof()
{
    local v=$1 r=$2
    taskset -c 2 perf record -q -e cycles -c 10007 -g -o $R/kprof.$v.$r.data $W/runlist -C $T/switch-objects/$v -s $R/kprof.$v.status.$r $R/empty.$v > /dev/null
}
export -f prof
export R T W
for r in 1 2; do
    for v in direct new; do $LOCK timeout -k 5 150 bash -c "prof $v $r"; done
done
for v in direct new; do
    perf report -i $R/kprof.$v.2.data --no-children --sort dso,sym --stdio 2>/dev/null | grep -v "^#" | grep "%" | head -70 > $R/kprof.$v.txt
done
echo kprof-done
