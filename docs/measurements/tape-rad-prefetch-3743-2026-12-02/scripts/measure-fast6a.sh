#!/usr/bin/env bash
# fast6a (num2 with the plain loop fetching the text a kilobyte ahead, its places as before) against num2 (round 22's tree): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast6a 539c558f8 >/dev/null 2>&1
git -C fast6a apply "$PWD"/zyd/fast4-src.patch && git -C fast6a apply "$PWD"/zyd/num2-src.patch && git -C fast6a apply "$PWD"/zyd/fast6a-src.patch && git -C fast6a diff --stat | tail -1
./bp-build.sh fast6a; tail -1 build-fast6a.log
./bp-shifts.sh fast6a; tail -1 shifts-fast6a.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("num2@$s=shifts-num2/compiler-$s" "fast6a@$s=shifts-fast6a/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast6a 5 "${args[@]}"
python3 ab-sweep.py sweep-fast6a/runs.tsv > sweep-fast6a/summary.txt 2>&1; tail -3 sweep-fast6a/summary.txt
echo done
} > measure-fast6a.log 2>&1
