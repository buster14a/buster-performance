#!/usr/bin/env bash
# fast7 (fast6 with the general block loop and the skipped groups' scan fetching the text ahead too) against fast6: eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast7 539c558f8 >/dev/null 2>&1
git -C fast7 apply "$PWD"/zyd/fast4-src.patch && git -C fast7 apply "$PWD"/zyd/num2-src.patch && git -C fast7 apply "$PWD"/zyd/fast7-src.patch && git -C fast7 diff --stat | tail -1
./bp-build.sh fast7; tail -1 build-fast7.log
./bp-shifts.sh fast7; tail -1 shifts-fast7.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast7@$s=shifts-fast7/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast7 5 "${args[@]}"
python3 ab-sweep.py sweep-fast7/runs.tsv > sweep-fast7/summary.txt 2>&1; tail -3 sweep-fast7/summary.txt
echo done
} > measure-fast7.log 2>&1
