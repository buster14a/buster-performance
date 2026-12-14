#!/usr/bin/env bash
# Two sweeps of eight placements on RAD's five units and sqlite3.c: the plans where the engine reads a list and the
# refused plans skipped (eng2) against the inert runs alone (eng10); then the object-like macros kept from their
# second use in an epoch (eng3) against eng2.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../eng3 962a5c53f >/dev/null 2>&1
git -C eng3 apply "$PWD"/eng3-src.patch && git -C eng3 diff --stat | tail -1
./bp-shifts.sh eng2; tail -1 shifts-eng2.log
./bp-shifts.sh eng3; tail -1 shifts-eng3.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng10@$s=shifts-eng10/compiler-$s" "eng2@$s=shifts-eng2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng2 5 "${args[@]}"
python3 ab-sweep.py sweep-eng2/runs.tsv > sweep-eng2/summary.txt 2>&1; tail -2 sweep-eng2/summary.txt
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng2@$s=shifts-eng2/compiler-$s" "eng3@$s=shifts-eng3/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng3 5 "${args[@]}"
python3 ab-sweep.py sweep-eng3/runs.tsv > sweep-eng3/summary.txt 2>&1; tail -2 sweep-eng3/summary.txt
echo done
} > measure-eng3.log 2>&1
