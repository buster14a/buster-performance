#!/usr/bin/env bash
# Round 26 again, after measure-r26.sh (whose `def1` name was taken by an older folder): r26def (a lazy #define's name
# slot fetched before its line's scan) built here, hash1 (r26def, and every name's hash and slot fetch made in a pass
# of their own before the lookups) from measure-r26.sh; both against fast9 (#3980's tree), eight placements, ten rounds.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
until grep -q "^done" measure-r26.log 2>/dev/null; do sleep 20; done
{
t=r26def
git -C repo worktree add --detach ../$t 539c558f8 >/dev/null 2>&1
git -C $t apply "$PWD"/zyd/fast4-src.patch && git -C $t apply "$PWD"/zyd/num2-src.patch && git -C $t apply "$PWD"/zyd/fast6-src.patch && git -C $t apply "$PWD"/zyd/$t-src.patch && git -C $t diff --stat | tail -1
./bp-build.sh $t; tail -1 build-$t.log
./bp-shifts.sh $t; tail -1 shifts-$t.log
ls shifts-hash1 | head -8
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast9@$s=shifts-fast9/compiler-$s" "r26def@$s=shifts-r26def/compiler-$s" "hash1@$s=shifts-hash1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 1300 ./bp-ab2.sh sweep-r26b 10 "${args[@]}"
python3 ab-sweep.py sweep-r26b/runs.tsv > sweep-r26b/summary.txt 2>&1; tail -4 sweep-r26b/summary.txt
echo done
} > measure-r26b.log 2>&1
