#!/usr/bin/env bash
# fast3 (main 539c558f8 with runs of plain blocks lexed by front_lex_plain, a function of its own)
# against m539 (main 539c558f8): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../m539 539c558f8 >/dev/null 2>&1
git -C repo worktree add --detach ../fast3 539c558f8 >/dev/null 2>&1
git -C fast3 apply "$PWD"/zyd/fast3-src.patch && git -C fast3 diff --stat | tail -1
[ -x m539/build/compiler ] || { ./bp-build.sh m539; tail -1 build-m539.log; }
./bp-build.sh fast3; tail -1 build-fast3.log
[ -d shifts-m539 ] || { ./bp-shifts.sh m539; tail -1 shifts-m539.log; }
./bp-shifts.sh fast3; tail -1 shifts-fast3.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("m539@$s=shifts-m539/compiler-$s" "fast3@$s=shifts-fast3/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-fast3 5 "${args[@]}"
python3 ab-sweep.py sweep-fast3/runs.tsv > sweep-fast3/summary.txt 2>&1; tail -3 sweep-fast3/summary.txt
echo done
} > measure-fast3.log 2>&1
