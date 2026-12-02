#!/usr/bin/env bash
# Round 26 against fast9 (#3980's tree): def1 (a lazy #define's name slot fetched before its line's scan) and hash1
# (def1, and every name's hash and slot fetch made in a pass of their own before the lookups); eight placements, ten
# rounds, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for t in def1 hash1; do
  git -C repo worktree add --detach ../$t 539c558f8 >/dev/null 2>&1
  git -C $t apply "$PWD"/zyd/fast4-src.patch && git -C $t apply "$PWD"/zyd/num2-src.patch && git -C $t apply "$PWD"/zyd/fast6-src.patch && git -C $t apply "$PWD"/zyd/$t-src.patch && git -C $t diff --stat | tail -1
  ./bp-build.sh $t; tail -1 build-$t.log
  ./bp-shifts.sh $t; tail -1 shifts-$t.log
done
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast9@$s=shifts-fast9/compiler-$s" "def1@$s=shifts-def1/compiler-$s" "hash1@$s=shifts-hash1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-r26 10 "${args[@]}"
python3 ab-sweep.py sweep-r26/runs.tsv > sweep-r26/summary.txt 2>&1; tail -4 sweep-r26/summary.txt
echo done
} > measure-r26.log 2>&1
