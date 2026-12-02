#!/usr/bin/env bash
# fast9 (fast8 with the plain loop not called for a block with a `/*`) against fast6: eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast9 539c558f8 >/dev/null 2>&1
git -C fast9 apply "$PWD"/zyd/fast4-src.patch && git -C fast9 apply "$PWD"/zyd/num2-src.patch && git -C fast9 apply "$PWD"/zyd/fast6-src.patch && git -C fast9 apply "$PWD"/zyd/fast9-src.patch && git -C fast9 diff --stat | tail -1
./bp-build.sh fast9; tail -1 build-fast9.log
./bp-shifts.sh fast9; tail -1 shifts-fast9.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast9@$s=shifts-fast9/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast9 5 "${args[@]}"
python3 ab-sweep.py sweep-fast9/runs.tsv > sweep-fast9/summary.txt 2>&1; tail -3 sweep-fast9/summary.txt
echo done
} > measure-fast9.log 2>&1
