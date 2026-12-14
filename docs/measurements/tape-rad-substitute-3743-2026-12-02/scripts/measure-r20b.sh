#!/usr/bin/env bash
# r20b (#3956's tree with front_substitute copying plain body runs and arguments in bulk) against r19 (#3956's tree):
# eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../r20b d1b96d917 >/dev/null 2>&1
git -C r20b apply "$PWD"/zyd/r18b-full.patch && git -C r20b apply "$PWD"/zyd/asrt1-src.patch && git -C r20b apply "$PWD"/zyd/subst2-src.patch && git -C r20b diff --stat | tail -1
./bp-build.sh r20b; tail -1 build-r20b.log
[ -d shifts-r19 ] || { ./bp-shifts.sh r19; tail -1 shifts-r19.log; }
./bp-shifts.sh r20b; tail -1 shifts-r20b.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("r19@$s=shifts-r19/compiler-$s" "r20b@$s=shifts-r20b/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-r20b 5 "${args[@]}"
python3 ab-sweep.py sweep-r20b/runs.tsv > sweep-r20b/summary.txt 2>&1; tail -3 sweep-r20b/summary.txt
echo done
} > measure-r20b.log 2>&1
