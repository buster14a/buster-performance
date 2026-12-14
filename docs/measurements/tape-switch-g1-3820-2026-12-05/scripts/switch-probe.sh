#!/bin/bash
# buster#3820 G1 (2026-12-05): the empty unit after small-unit.patch (the branch at bd2a275e with a small unit's base
# pages, small first tables and one populate call, the ELF writer's tables in one span, the front's and the
# generator's states laid out so that an empty unit writes fewer of their pages, no padded copy in tape_intern, one
# stat fewer). Against the direct path (c84011a1's -c) and that commit's best probe (small-probe.patch, bits 15): 500
# empty compiles and Lua's 33 units a round, the variants' order rotating each round, round 0 a warm-up. Each build
# and round holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
ST=$T/switch-tree
PT=$T/small-tree
R=$W/results/switch-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: the empty unit after the small-unit change" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R
if [ ! -x $ST/build/compiler ]; then
    rm -rf "${ST:?}"
    git init -q $ST
    git -C $ST fetch -q --depth 1 https://github.com/buster14a/buster bd2a275eae7b848ad23f340019c8b2a8b5bdf5c8
    git -C $ST checkout -q --detach FETCH_HEAD
    (cd $ST && git apply $W/probe/small-unit.patch) || { echo patch-failed; exit 1; }
    (cd $ST && $LOCK timeout -k 15 900 ./build.sh --config Release) > $R/build.log 2>&1 || { echo build-failed; exit 1; }
fi
N=$ST/build/compiler
B=$PT/build/compiler
mkdir -p $T/switch-objects
for i in $(seq 1 500); do echo "$B -c $W/empty.c -o empty.o"; done > $R/empty.direct
for i in $(seq 1 500); do echo "$B --tape -c $W/empty.c -o empty.o"; done > $R/empty.bits15
for i in $(seq 1 500); do echo "$N -c $W/empty.c -o empty.o"; done > $R/empty.new
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B |" $W/lists/lua.tape > $R/lua.direct
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B --tape |" $W/lists/lua.tape > $R/lua.bits15
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$N |" $W/lists/lua.tape > $R/lua.new
grep -c "$PT\|$ST" $R/lua.direct $R/lua.bits15 $R/lua.new
round()
{
    local r=$1 k v bits variants
    variants=(direct bits15 new)
    for k in 0 1 2; do
        v=${variants[$(( (k + r) % 3 ))]}
        for corpus in empty lua; do
            bits=0; [ $v = bits15 ] && bits=15
            mkdir -p $T/switch-objects/$v
            BUSTER_PROBE_SMALL=$bits taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults -o $R/$corpus.$v.$r \
                $W/runlist -C $T/switch-objects/$v -s $R/$corpus.$v.status.$r $R/$corpus.$v > /dev/null
        done
    done
}
export -f round
export R T W
for r in $(seq 0 10); do $LOCK timeout -k 5 150 bash -c "round $r"; done
VARIANTS="direct bits15 new" bash $W/probe/heap-summarize.sh $R > $R/summary.tsv 2>&1
echo switch-probe-done
