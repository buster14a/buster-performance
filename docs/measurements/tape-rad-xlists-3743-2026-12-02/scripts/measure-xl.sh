#!/usr/bin/env bash
# xl (dr1 with an X-macro list's entries read by masks, two names pasted from the identifier table, and a list plan's
# markers found by masks) against dr1: eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../xl fd2663b8f >/dev/null 2>&1
git -C xl apply "$PWD"/zyd/xl-full.patch && git -C xl diff --stat | tail -1
./bp-build.sh xl; tail -1 build-xl.log
./bp-shifts.sh xl; tail -1 shifts-xl.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("dr1@$s=shifts-dr1/compiler-$s" "xl@$s=shifts-xl/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-xl 5 "${args[@]}"
python3 ab-sweep.py sweep-xl/runs.tsv > sweep-xl/summary.txt 2>&1; tail -3 sweep-xl/summary.txt
echo done
} > measure-xl.log 2>&1
