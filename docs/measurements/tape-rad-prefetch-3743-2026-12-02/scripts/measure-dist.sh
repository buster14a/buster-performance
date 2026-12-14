#!/usr/bin/env bash
# The name lookups' distance: names hashed and their pairs fetched 16 (ahead16) or 4 (ahead4) names ahead, against
# fast6's 8: eight placements, RAD's five units, Zydis alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
for t in ahead16 ahead4; do
  git -C repo worktree add --detach ../$t 539c558f8 >/dev/null 2>&1
  git -C $t apply "$PWD"/zyd/fast4-src.patch && git -C $t apply "$PWD"/zyd/num2-src.patch && git -C $t apply "$PWD"/zyd/fast6-src.patch && git -C $t apply "$PWD"/zyd/$t-src.patch && git -C $t diff --stat | tail -1
  ./bp-build.sh $t; tail -1 build-$t.log
  ./bp-shifts.sh $t; tail -1 shifts-$t.log
done
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("fast6@$s=shifts-fast6/compiler-$s" "ahead16@$s=shifts-ahead16/compiler-$s" "ahead4@$s=shifts-ahead4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-dist 5 "${args[@]}"
python3 ab-sweep.py sweep-dist/runs.tsv > sweep-dist/summary.txt 2>&1; tail -4 sweep-dist/summary.txt
echo done
} > measure-dist.log 2>&1
