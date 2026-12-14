#!/usr/bin/env bash
# r18 (#3954's tree with an #if line's tokens made straight from its text and evaluated, its white space C's) against
# r17final (#3954's tree): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../r18 d1b96d917 >/dev/null 2>&1
git -C r18 apply "$PWD"/zyd/r18-full.patch && git -C r18 diff --stat | tail -1
./bp-build.sh r18; tail -1 build-r18.log
[ -d shifts-r17final ] || { ./bp-shifts.sh r17final; tail -1 shifts-r17final.log; }
./bp-shifts.sh r18; tail -1 shifts-r18.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("r17final@$s=shifts-r17final/compiler-$s" "r18@$s=shifts-r18/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-r18 5 "${args[@]}"
python3 ab-sweep.py sweep-r18/runs.tsv > sweep-r18/summary.txt 2>&1; tail -3 sweep-r18/summary.txt
echo done
} > measure-r18.log 2>&1
