#!/usr/bin/env bash
# r18b (#3954's tree with #if lines read directly where simple, else their tokens made from the text and evaluated) against
# r17final (#3954's tree): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../r18b d1b96d917 >/dev/null 2>&1
git -C r18b apply "$PWD"/zyd/r18b-full.patch && git -C r18b diff --stat | tail -1
./bp-build.sh r18b; tail -1 build-r18b.log
[ -d shifts-r17final ] || { ./bp-shifts.sh r17final; tail -1 shifts-r17final.log; }
./bp-shifts.sh r18b; tail -1 shifts-r18b.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("r17final@$s=shifts-r17final/compiler-$s" "r18b@$s=shifts-r18b/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-r18b 5 "${args[@]}"
python3 ab-sweep.py sweep-r18b/runs.tsv > sweep-r18b/summary.txt 2>&1; tail -3 sweep-r18b/summary.txt
echo done
} > measure-r18b.log 2>&1
