#!/usr/bin/env bash
# r19 (#3955's tree with plans whose expansion holds a # of a marker, a __LINE__ and a __FILE__: assert's) against r18b
# (#3955's tree): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../r19 d1b96d917 >/dev/null 2>&1
git -C r19 apply "$PWD"/zyd/r18b-full.patch && git -C r19 apply "$PWD"/zyd/asrt1-src.patch && git -C r19 diff --stat | tail -1
./bp-build.sh r19; tail -1 build-r19.log
[ -d shifts-r18b ] || { ./bp-shifts.sh r18b; tail -1 shifts-r18b.log; }
./bp-shifts.sh r19; tail -1 shifts-r19.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("r18b@$s=shifts-r18b/compiler-$s" "r19@$s=shifts-r19/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-r19 5 "${args[@]}"
python3 ab-sweep.py sweep-r19/runs.tsv > sweep-r19/summary.txt 2>&1; tail -3 sweep-r19/summary.txt
echo done
} > measure-r19.log 2>&1
