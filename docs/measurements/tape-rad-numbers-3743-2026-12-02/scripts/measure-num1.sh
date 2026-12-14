#!/usr/bin/env bash
# num1 (fast4 with the numbers converted eight at a time in vectors) against fast4 (round 21's tree): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../num1 539c558f8 >/dev/null 2>&1
git -C num1 apply "$PWD"/zyd/fast4-src.patch && git -C num1 apply "$PWD"/zyd/num1-src.patch && git -C num1 diff --stat | tail -1
./bp-build.sh num1; tail -1 build-num1.log
./bp-shifts.sh num1; tail -1 shifts-num1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast4@$s=shifts-fast4/compiler-$s" "num1@$s=shifts-num1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-num1 5 "${args[@]}"
python3 ab-sweep.py sweep-num1/runs.tsv > sweep-num1/summary.txt 2>&1; tail -3 sweep-num1/summary.txt
echo done
} > measure-num1.log 2>&1
