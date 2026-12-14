#!/usr/bin/env bash
# lc1 (#3952 with lazy lines that pass a block comment closed on the line) against final1 (#3952): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../lc1 dbfdcc07e >/dev/null 2>&1
git -C lc1 apply "$PWD"/zyd/lc1-src.patch && git -C lc1 diff --stat | tail -1
./bp-build.sh lc1; tail -1 build-lc1.log
./bp-shifts.sh final1; tail -1 shifts-final1.log
./bp-shifts.sh lc1; tail -1 shifts-lc1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("final1@$s=shifts-final1/compiler-$s" "lc1@$s=shifts-lc1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-lc1 5 "${args[@]}"
python3 ab-sweep.py sweep-lc1/runs.tsv > sweep-lc1/summary.txt 2>&1; tail -3 sweep-lc1/summary.txt
echo done
} > measure-lc1.log 2>&1
