#!/usr/bin/env bash
# Round 25's candidates again, ten rounds at each of eight placements: fast6 (#3958's tree), fast9 (line comments in
# the one plain loop) and fast12 (comment-free runs and comments' runs in two functions).
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "fast9@$s=shifts-fast9/compiler-$s" "fast12@$s=shifts-fast12/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-final25 10 "${args[@]}"
python3 ab-sweep.py sweep-final25/runs.tsv > sweep-final25/summary.txt 2>&1; tail -3 sweep-final25/summary.txt
echo done
} > measure-final25.log 2>&1
