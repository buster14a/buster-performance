#!/usr/bin/env bash
# The first commit alone (c1: eng6 without the object-like expansions kept from their second use) against eng6:
# eight placements; after measure-eng6.sh is done.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q "^done" measure-eng6.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../c1 962a5c53f >/dev/null 2>&1
git -C c1 apply "$PWD"/c1-src.patch && git -C c1 diff --stat | tail -1
./bp-shifts.sh c1; tail -1 shifts-c1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("c1@$s=shifts-c1/compiler-$s" "eng6@$s=shifts-eng6/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-c1 5 "${args[@]}"
python3 ab-sweep.py sweep-c1/runs.tsv > sweep-c1/summary.txt 2>&1; tail -2 sweep-c1/summary.txt
echo done
} > measure-c1.log 2>&1
