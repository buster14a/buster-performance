#!/usr/bin/env bash
# fast6 (num2 with the plain loop fetching the text a kilobyte ahead and storing 32 places without a branch) against num2 (round 22's tree): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast6 539c558f8 >/dev/null 2>&1
git -C fast6 apply "$PWD"/zyd/fast4-src.patch && git -C fast6 apply "$PWD"/zyd/num2-src.patch && git -C fast6 apply "$PWD"/zyd/fast6-src.patch && git -C fast6 diff --stat | tail -1
./bp-build.sh fast6; tail -1 build-fast6.log
./bp-shifts.sh fast6; tail -1 shifts-fast6.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("num2@$s=shifts-num2/compiler-$s" "fast6@$s=shifts-fast6/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast6 5 "${args[@]}"
python3 ab-sweep.py sweep-fast6/runs.tsv > sweep-fast6/summary.txt 2>&1; tail -3 sweep-fast6/summary.txt
echo done
} > measure-fast6.log 2>&1
