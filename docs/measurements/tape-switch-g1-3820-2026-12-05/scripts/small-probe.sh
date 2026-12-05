#!/bin/bash
# buster#3820 G1 (2026-12-05): the empty unit's fixed costs, a probe of four changes. One binary (the G1 commit with
# small-probe.patch, its switches in BUSTER_PROBE_SMALL's bits: 1 a small main file naming no include, import or embed
# takes base pages for its heap and 2,048 first slots; 2 the huge-page mode is read only when a span needs it; 4
# tape_intern without the padded copy; 8 a small unit's tables start small), against the direct path in the same
# binary: 500 empty compiles and Lua's 33 units a round, the variants' order rotating each round, round 0 a warm-up.
# Each build and round holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
PT=$T/small-tree
R=$W/results/small-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: the empty unit's fixed costs, a probe" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R
if [ ! -x $PT/build/compiler ]; then
    rm -rf "${PT:?}"
    git init -q $PT
    git -C $PT fetch -q --depth 1 https://github.com/buster14a/buster c84011a1f0fa8f7aceec75da863311f04f2b5401
    git -C $PT checkout -q --detach FETCH_HEAD
    (cd $PT && git apply $W/probe/small-probe.patch) || { echo patch-failed; exit 1; }
    (cd $PT && $LOCK timeout -k 15 900 ./build.sh --config Release) > $R/build.log 2>&1 || { echo build-failed; exit 1; }
fi
B=$PT/build/compiler
mkdir -p $T/small-objects
for i in $(seq 1 500); do echo "$B -c $W/empty.c -o empty.o"; done > $R/empty.direct
for i in $(seq 1 500); do echo "$B --tape -c $W/empty.c -o empty.o"; done > $R/empty.tape
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B |" $W/lists/lua.tape > $R/lua.direct
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B --tape |" $W/lists/lua.tape > $R/lua.tape
grep -c "$PT" $R/lua.direct $R/lua.tape
round()
{
    local r=$1 k v list bits variants
    variants=(direct bits0 bits1 bits3 bits7 bits15)
    for k in 0 1 2 3 4 5; do
        v=${variants[$(( (k + r) % 6 ))]}
        for corpus in empty lua; do
            list=$R/$corpus.tape; bits=${v#bits}
            [ $v = direct ] && { list=$R/$corpus.direct; bits=0; }
            mkdir -p $T/small-objects/$v
            BUSTER_PROBE_SMALL=$bits taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults -o $R/$corpus.$v.$r \
                $W/runlist -C $T/small-objects/$v -s $R/$corpus.$v.status.$r $list > /dev/null
        done
    done
}
export -f round
export R T W
for r in $(seq 0 10); do $LOCK timeout -k 5 150 bash -c "round $r"; done
echo small-probe-done
