#!/bin/bash
# buster#3820 G1 (2026-12-05): the empty unit after small3.patch over a9acc98e (a small unit's window 512 and
# segment 128, macros 288, the paste sink made at its first use, the populate ending at the texts' last page),
# against a9acc98e and the direct path (c84011a1 -c): 500 empty compiles and Lua's 33 units a round, the variants'
# order rotating each round, round 0 a warm-up. Each build and round holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/small3-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: a small unit's populated pages" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R
dir=$T/small3-tree
if [ ! -x $dir/build/compiler ]; then
    rm -rf "${dir:?}"
    git init -q $dir
    git -C $dir fetch -q --depth 1 https://github.com/buster14a/buster a9acc98e2dfe82c1e59c9345b1f056496956ef49
    git -C $dir checkout -q --detach FETCH_HEAD
    (cd $dir && git apply $W/probe/small3.patch) || { echo tree-failed; exit 1; }
    git -C $dir diff --stat
    (cd $dir && $LOCK timeout -k 15 900 ./build.sh --config Release) > $R/build.small3-tree.log 2>&1
    [ -x $dir/build/compiler ] || { echo build-failed; exit 1; }
fi
D=$T/small-tree/build/compiler
declare -A BIN=( [direct]=$D [base]=$T/switch-tree/build/compiler [small3]=$T/small3-tree/build/compiler )
mkdir -p $T/small3-objects
for v in direct base small3; do
    B=${BIN[$v]}
    for i in $(seq 1 500); do echo "$B -c $W/empty.c -o empty.o"; done > $R/empty.$v
    sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B |" $W/lists/lua.tape > $R/lua.$v
done
grep -c "build/compiler" $R/lua.direct $R/lua.small3
round()
{
    local r=$1 k v variants
    variants=(direct base small3)
    for k in 0 1 2; do
        v=${variants[$(( (k + r) % 3 ))]}
        for corpus in empty lua; do
            mkdir -p $T/small3-objects/$v
            taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults -o $R/$corpus.$v.$r \
                $W/runlist -C $T/small3-objects/$v -s $R/$corpus.$v.status.$r $R/$corpus.$v > /dev/null
        done
    done
}
export -f round
export R T W
for r in $(seq 0 16); do $LOCK timeout -k 5 200 bash -c "round $r"; done
VARIANTS="direct base small3" bash $W/probe/heap-summarize.sh $R > $R/summary.tsv 2>&1
echo small3-probe-done
