#!/usr/bin/env bash
# names2 (num2 with a cache of the long names and the names not in their pair the lexer looked up lately) against num2 (round 22's tree): eight placements,
# RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../names2 539c558f8 >/dev/null 2>&1
git -C names2 apply "$PWD"/zyd/fast4-src.patch && git -C names2 apply "$PWD"/zyd/num2-src.patch && git -C names2 apply "$PWD"/zyd/names2-src.patch && git -C names2 diff --stat | tail -1
./bp-build.sh names2; tail -1 build-names2.log
./bp-shifts.sh names2; tail -1 shifts-names2.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("num2@$s=shifts-num2/compiler-$s" "names2@$s=shifts-names2/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-names2 5 "${args[@]}"
python3 ab-sweep.py sweep-names2/runs.tsv > sweep-names2/summary.txt 2>&1; tail -3 sweep-names2/summary.txt
echo done
} > measure-names2.log 2>&1
