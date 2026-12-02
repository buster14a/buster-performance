#!/usr/bin/env bash
# zt1 (main+#3951 with the masked argument scan, inline plan and capacity tests, and plain plans copied by runs)
# against grow4 (main+#3951): eight placements, RAD's five units, Zydis's amalgamation alone and sqlite3.c.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-zyd3.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../zt1 962a5c53f >/dev/null 2>&1
git -C zt1 apply "$PWD"/zyd/zyd1-src.patch && git -C zt1 diff --stat | tail -1
./bp-build.sh zt1; tail -1 build-zt1.log
./bp-shifts.sh zt1; tail -1 shifts-zt1.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("grow4@$s=shifts-grow4/compiler-$s" "zt1@$s=shifts-zt1/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-zt1 5 "${args[@]}"
python3 ab-sweep.py sweep-zt1/runs.tsv > sweep-zt1/summary.txt 2>&1; tail -3 sweep-zt1/summary.txt
echo done
} > measure-zyd4.log 2>&1
