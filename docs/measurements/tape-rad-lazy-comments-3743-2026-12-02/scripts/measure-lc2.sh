#!/usr/bin/env bash
# lc2 (lc1 with a system header's redefinition of a lazy macro, never read, recorded lazily in its place) against final1
# (#3952): eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../lc2 dbfdcc07e >/dev/null 2>&1
git -C lc2 apply "$PWD"/zyd/lc2-src.patch && git -C lc2 diff --stat | tail -1
./bp-build.sh lc2; tail -1 build-lc2.log
./bp-shifts.sh lc2; tail -1 shifts-lc2.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("final1@$s=shifts-final1/compiler-$s" "lc2@$s=shifts-lc2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-lc2 5 "${args[@]}"
python3 ab-sweep.py sweep-lc2/runs.tsv > sweep-lc2/summary.txt 2>&1; tail -3 sweep-lc2/summary.txt
echo done
} > measure-lc2.log 2>&1
