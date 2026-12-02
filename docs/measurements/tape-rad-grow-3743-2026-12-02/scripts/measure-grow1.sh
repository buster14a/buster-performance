#!/usr/bin/env bash
# The identifier table's growth pipelined (grow1: #3950's tree with the next block hashed and its new lines fetched
# while one is inserted, long names' tails two blocks ahead) against #3950's tree (eng8): eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../grow1 962a5c53f >/dev/null 2>&1
git -C grow1 apply "$PWD"/grow1-src.patch && git -C grow1 diff --stat | tail -1
./bp-shifts.sh grow1; tail -1 shifts-grow1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng8@$s=shifts-eng8/compiler-$s" "grow1@$s=shifts-grow1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-grow1 5 "${args[@]}"
python3 ab-sweep.py sweep-grow1/runs.tsv > sweep-grow1/summary.txt 2>&1; tail -2 sweep-grow1/summary.txt
echo done
} > measure-grow1.log 2>&1
