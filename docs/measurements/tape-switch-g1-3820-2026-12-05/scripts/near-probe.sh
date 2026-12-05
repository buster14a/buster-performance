#!/bin/bash
# buster#3820 G1 (2026-12-05): the empty unit after the near region (near.patch over a9acc98e: the tables every unit
# writes in the arena first 768 MB, aligned to a gigabyte, the front span after them; a small unit heap from the page
# after its text), with and without the small unit populate, against a9acc98e and the direct path (c84011a1 -c):
# 500 empty compiles and Lua 33 units a round, the variants order rotating each round, round 0 a warm-up. Each build
# and round holds the lock on its own.
set -uo pipefail
W=$HOME/buster-fast-bench/3820-claude-g1
T=/tmp/3820-claude-g1
R=$W/results/near-probe
LOCK=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=3820-claude-g1 EXCLUSIVE_TITLE="buster#3820 G1: the empty unit after the near region" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3820
mkdir -p $R
make_tree()
{
    local dir=$1 nopop=$2
    rm -rf "${dir:?}"
    git init -q $dir
    git -C $dir fetch -q --depth 1 https://github.com/buster14a/buster a9acc98e2dfe82c1e59c9345b1f056496956ef49
    git -C $dir checkout -q --detach FETCH_HEAD
    (cd $dir && git apply $W/probe/near.patch) || return 1
    if [ $nopop = 1 ]; then
        sed -i "s/        if (ok \&\& end <= F->heap_limit)/        if (ok \&\& end <= F->heap_limit \&\& main_size == UINT64_MAX)/" $dir/src/buster/compiler/c_tape_front.c
        grep -c "main_size == UINT64_MAX" $dir/src/buster/compiler/c_tape_front.c || return 1
    fi
    (cd $dir && $LOCK timeout -k 15 900 ./build.sh --config Release) > $R/build.$(basename $dir).log 2>&1
}
for t in near nearnp; do
    if [ ! -x $T/$t-tree/build/compiler ]; then
        np=0; [ $t = nearnp ] && np=1
        make_tree $T/$t-tree $np || { echo "tree-failed $t"; exit 1; }
    fi
done
D=$T/small-tree/build/compiler
declare -A BIN=( [direct]=$D [base]=$T/switch-tree/build/compiler [near]=$T/near-tree/build/compiler [nearnp]=$T/nearnp-tree/build/compiler )
mkdir -p $T/near-objects
for v in direct base near nearnp; do
    B=${BIN[$v]}
    for i in $(seq 1 500); do echo "$B -c $W/empty.c -o empty.o"; done > $R/empty.$v
    sed "s|^/tmp/3820-claude-g1/tree/build/compiler --tape |$B |" $W/lists/lua.tape > $R/lua.$v
done
grep -c "build/compiler" $R/lua.direct $R/lua.near
round()
{
    local r=$1 k v variants
    variants=(direct base near nearnp)
    for k in 0 1 2 3; do
        v=${variants[$(( (k + r) % 4 ))]}
        for corpus in empty lua; do
            mkdir -p $T/near-objects/$v
            taskset -c 2 perf stat -x, -e task-clock,cycles:u,cycles:k,instructions:u,page-faults -o $R/$corpus.$v.$r \
                $W/runlist -C $T/near-objects/$v -s $R/$corpus.$v.status.$r $R/$corpus.$v > /dev/null
        done
    done
}
export -f round
export R T W
for r in $(seq 0 10); do $LOCK timeout -k 5 200 bash -c "round $r"; done
VARIANTS="direct base near nearnp" bash $W/probe/heap-summarize.sh $R > $R/summary.tsv 2>&1
echo near-probe-done
