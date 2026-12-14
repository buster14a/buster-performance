#!/usr/bin/env bash
# fast8 (fast6 with line comments in the plain loop) against fast6: eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast8 539c558f8 >/dev/null 2>&1
git -C fast8 apply "$PWD"/zyd/fast4-src.patch && git -C fast8 apply "$PWD"/zyd/num2-src.patch && git -C fast8 apply "$PWD"/zyd/fast6-src.patch && git -C fast8 apply "$PWD"/zyd/fast8-src.patch && git -C fast8 diff --stat | tail -1
./bp-build.sh fast8; tail -1 build-fast8.log
./bp-shifts.sh fast8; tail -1 shifts-fast8.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast8@$s=shifts-fast8/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast8 5 "${args[@]}"
python3 ab-sweep.py sweep-fast8/runs.tsv > sweep-fast8/summary.txt 2>&1; tail -3 sweep-fast8/summary.txt
echo done
} > measure-fast8.log 2>&1
