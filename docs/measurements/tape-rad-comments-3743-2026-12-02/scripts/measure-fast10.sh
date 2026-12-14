#!/usr/bin/env bash
# fast10 (fast9 with a comment's bytes given zero codes, not masks) against fast6 and fast9: eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast10 539c558f8 >/dev/null 2>&1
git -C fast10 apply "$PWD"/zyd/fast4-src.patch && git -C fast10 apply "$PWD"/zyd/num2-src.patch && git -C fast10 apply "$PWD"/zyd/fast6-src.patch && git -C fast10 apply "$PWD"/zyd/fast10-src.patch && git -C fast10 diff --stat | tail -1
./bp-build.sh fast10; tail -1 build-fast10.log
./bp-shifts.sh fast10; tail -1 shifts-fast10.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast9@$s=shifts-fast9/compiler-$s" "fast10@$s=shifts-fast10/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-fast10 5 "${args[@]}"
python3 ab-sweep.py sweep-fast10/runs.tsv > sweep-fast10/summary.txt 2>&1; tail -3 sweep-fast10/summary.txt
echo done
} > measure-fast10.log 2>&1
