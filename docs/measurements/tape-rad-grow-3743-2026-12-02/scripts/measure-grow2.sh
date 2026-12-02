#!/usr/bin/env bash
# The next line's #define name fetched (grow2: grow1 with front_define_next_fetched) against grow1: eight placements;
# after measure-grow1.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-grow1.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../grow2 962a5c53f >/dev/null 2>&1
git -C grow2 apply "$PWD"/grow2-src.patch && git -C grow2 diff --stat | tail -1
./bp-shifts.sh grow2; tail -1 shifts-grow2.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("grow1@$s=shifts-grow1/compiler-$s" "grow2@$s=shifts-grow2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-grow2 5 "${args[@]}"
python3 ab-sweep.py sweep-grow2/runs.tsv > sweep-grow2/summary.txt 2>&1; tail -2 sweep-grow2/summary.txt
echo done
} > measure-grow2.log 2>&1
