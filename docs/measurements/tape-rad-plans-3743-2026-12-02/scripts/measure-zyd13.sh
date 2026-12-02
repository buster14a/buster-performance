#!/usr/bin/env bash
# zt4 against grow4 (main+#3951): eight placements, RAD's five units, Zydis's amalgamation alone and sqlite3.c.
# After measure-pf1.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-pf1.log 2>/dev/null; do sleep 20; done
./bp-shifts.sh zt4; tail -1 shifts-zt4.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("grow4@$s=shifts-grow4/compiler-$s" "zt4@$s=shifts-zt4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-zt4 5 "${args[@]}"
python3 ab-sweep.py sweep-zt4/runs.tsv > sweep-zt4/summary.txt 2>&1; tail -3 sweep-zt4/summary.txt
echo done
} > measure-zyd13.log 2>&1
