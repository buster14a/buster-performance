#!/usr/bin/env bash
# The identifier table's growth with the next block's lines fetched and no tails fetched (grow3b), and with every
# slot's tail fetched two blocks ahead without a test (grow3c), against #3950's tree (eng8): one sweep of the three,
# eight placements; after measure-grow2.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-grow2.log 2>/dev/null; do sleep 20; done
for t in grow3b grow3c; do git -C repo worktree add --detach ../$t 962a5c53f >/dev/null 2>&1; git -C $t apply "$PWD"/$t-src.patch && git -C $t diff --stat | tail -1; done
./bp-shifts.sh grow3b; tail -1 shifts-grow3b.log
./bp-shifts.sh grow3c; tail -1 shifts-grow3c.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng8@$s=shifts-eng8/compiler-$s" "grow3b@$s=shifts-grow3b/compiler-$s" "grow3c@$s=shifts-grow3c/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-grow3 4 "${args[@]}"
python3 ab-sweep.py sweep-grow3/runs.tsv > sweep-grow3/summary.txt 2>&1; tail -3 sweep-grow3/summary.txt
echo done
} > measure-grow3.log 2>&1
