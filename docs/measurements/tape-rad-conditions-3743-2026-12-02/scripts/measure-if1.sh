#!/usr/bin/env bash
# if1 (xlf with #if and #elif lines of simple terms read straight from the text) against xlns (the X-list round, the
# same code but for an unreachable block): eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../if1 fd2663b8f >/dev/null 2>&1
git -C if1 apply "$PWD"/zyd/if1-full.patch && git -C if1 diff --stat | tail -1
./bp-build.sh if1; tail -1 build-if1.log
./bp-shifts.sh if1; tail -1 shifts-if1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("xlns@$s=shifts-xlns/compiler-$s" "if1@$s=shifts-if1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-if1 5 "${args[@]}"
python3 ab-sweep.py sweep-if1/runs.tsv > sweep-if1/summary.txt 2>&1; tail -3 sweep-if1/summary.txt
echo done
} > measure-if1.log 2>&1
