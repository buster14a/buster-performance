#!/usr/bin/env bash
# dr1 (#3953's tree with a run of #define lines taken in one loop, a new name's bytes stored inline, and a plain plan's
# room bound without counting its markers) against lcfinal (#3953's tree): eight placements, RAD's five units, Zydis
# alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../dr1 fd2663b8f >/dev/null 2>&1
git -C dr1 apply "$PWD"/zyd/dr1-full.patch && git -C dr1 diff --stat | tail -1
./bp-build.sh dr1; tail -1 build-dr1.log
[ -d shifts-lcfinal ] || { ./bp-shifts.sh lcfinal; tail -1 shifts-lcfinal.log; }
./bp-shifts.sh dr1; tail -1 shifts-dr1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("lcfinal@$s=shifts-lcfinal/compiler-$s" "dr1@$s=shifts-dr1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-dr1 5 "${args[@]}"
python3 ab-sweep.py sweep-dr1/runs.tsv > sweep-dr1/summary.txt 2>&1; tail -3 sweep-dr1/summary.txt
echo done
} > measure-dr1.log 2>&1
