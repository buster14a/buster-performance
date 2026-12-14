#!/bin/bash
# buster#3820 G1 (2026-12-05): the empty unit's front heap, a probe. One binary (the G1 commit with a knob,
# BUSTER_PROBE_TAPE_HEAP: 1 gives a main file under 64 KB a heap of base pages, 2 that and a first identifier table
# of 2,048 slots), against the direct path in the same binary: 500 empty compiles and Lua's 33 units a round, the
# variants' order rotating each round, round 0 a warm-up. Each build and round holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
PT=$T/probe-tree
R=$W/results/heap-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: the empty unit's heap, a probe" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R
if [ ! -x $PT/build/compiler ]; then
    rm -rf "${PT:?}"
    git init -q $PT
    git -C $PT fetch -q --depth 1 https://github.com/buster14a/buster c84011a1f0fa8f7aceec75da863311f04f2b5401
    git -C $PT checkout -q --detach FETCH_HEAD
    (cd $PT && patch -p1 < $W/probe/heap-probe.patch) || exit 1
    (cd $PT && $LOCK timeout -k 15 900 ./build.sh --config Release) > $R/build.log 2>&1 || { echo build-failed; exit 1; }
fi
B=$PT/build/compiler
mkdir -p $T/heap-objects
for i in $(seq 1 500); do echo "$B -c $W/empty.c -o empty.o"; done > $R/empty.direct
for i in $(seq 1 500); do echo "$B --tape -c $W/empty.c -o empty.o"; done > $R/empty.tape
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B |" $W/lists/lua.tape > $R/lua.direct
sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B --tape |" $W/lists/lua.tape > $R/lua.tape
grep -c "$PT" $R/lua.direct $R/lua.tape
round()
{
    local r=$1 k v list knob variants
    variants=(direct tape0 tape1 tape2)
    for k in 0 1 2 3; do
        v=${variants[$(( (k + r) % 4 ))]}
        for corpus in empty lua; do
            list=$R/$corpus.tape; knob=${v#tape}
            [ $v = direct ] && { list=$R/$corpus.direct; knob=0; }
            mkdir -p $T/heap-objects/$v
            BUSTER_PROBE_TAPE_HEAP=$knob taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults -o $R/$corpus.$v.$r \
                $W/runlist -C $T/heap-objects/$v -s $R/$corpus.$v.status.$r $list > /dev/null
        done
    done
}
export -f round
export R T W
for r in $(seq 0 9); do $LOCK timeout -k 5 120 bash -c "round $r"; done
echo heap-probe-done
