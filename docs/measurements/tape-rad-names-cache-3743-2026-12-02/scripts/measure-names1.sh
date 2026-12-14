#!/usr/bin/env bash
# names1 (num2 with a cache of the names the lexer looked up lately) against num2 (round 22's tree): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../names1 539c558f8 >/dev/null 2>&1
git -C names1 apply "$PWD"/zyd/fast4-src.patch && git -C names1 apply "$PWD"/zyd/num2-src.patch && git -C names1 apply "$PWD"/zyd/names1-src.patch && git -C names1 diff --stat | tail -1
./bp-build.sh names1; tail -1 build-names1.log
./bp-shifts.sh names1; tail -1 shifts-names1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("num2@$s=shifts-num2/compiler-$s" "names1@$s=shifts-names1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-names1 5 "${args[@]}"
python3 ab-sweep.py sweep-names1/runs.tsv > sweep-names1/summary.txt 2>&1; tail -3 sweep-names1/summary.txt
echo done
} > measure-names1.log 2>&1
