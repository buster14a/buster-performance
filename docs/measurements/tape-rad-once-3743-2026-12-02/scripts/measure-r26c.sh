#!/usr/bin/env bash
# once1 (hash1, and an #include's #pragma-once test over the files with #pragma once alone) against fast9 and hash1,
# after measure-r26b.sh: eight placements, ten rounds, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
until grep -q "^done" measure-r26b.log 2>/dev/null; do sleep 20; done
{
t=once1
git -C repo worktree add --detach ../$t 539c558f8 >/dev/null 2>&1
git -C $t apply "$PWD"/zyd/fast4-src.patch && git -C $t apply "$PWD"/zyd/num2-src.patch && git -C $t apply "$PWD"/zyd/fast6-src.patch && git -C $t apply "$PWD"/zyd/$t-src.patch && git -C $t diff --stat | tail -1
./bp-build.sh $t; tail -1 build-$t.log
./bp-shifts.sh $t; tail -1 shifts-$t.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast9@$s=shifts-fast9/compiler-$s" "hash1@$s=shifts-hash1/compiler-$s" "once1@$s=shifts-once1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-r26c 10 "${args[@]}"
python3 ab-sweep.py sweep-r26c/runs.tsv > sweep-r26c/summary.txt 2>&1; tail -4 sweep-r26c/summary.txt
echo done
} > measure-r26c.log 2>&1
