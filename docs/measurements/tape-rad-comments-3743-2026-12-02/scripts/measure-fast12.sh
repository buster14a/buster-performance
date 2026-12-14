#!/usr/bin/env bash
# fast12 (comment-free runs in front_lex_plain as fast6, runs with line comments in a second function) against fast6 and fast9: eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../fast12 539c558f8 >/dev/null 2>&1
git -C fast12 apply "$PWD"/zyd/fast4-src.patch && git -C fast12 apply "$PWD"/zyd/num2-src.patch && git -C fast12 apply "$PWD"/zyd/fast6-src.patch && git -C fast12 apply "$PWD"/zyd/fast12-src.patch && git -C fast12 diff --stat | tail -1
./bp-build.sh fast12; tail -1 build-fast12.log
./bp-shifts.sh fast12; tail -1 shifts-fast12.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast9@$s=shifts-fast9/compiler-$s" "fast12@$s=shifts-fast12/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-fast12 5 "${args[@]}"
python3 ab-sweep.py sweep-fast12/runs.tsv > sweep-fast12/summary.txt 2>&1; tail -3 sweep-fast12/summary.txt
echo done
} > measure-fast12.log 2>&1
