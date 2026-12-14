#!/usr/bin/env bash
# xlp (the X-macro entries' scan by masks with the kinds picked out of three loads by permutes, no gathers) against
# xlns (no masked scan): eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../xlp fd2663b8f >/dev/null 2>&1
git -C xlp apply "$PWD"/zyd/xlp-full.patch && git -C xlp diff --stat | tail -1
./bp-build.sh xlp; tail -1 build-xlp.log
./bp-shifts.sh xlp; tail -1 shifts-xlp.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("xlns@$s=shifts-xlns/compiler-$s" "xlp@$s=shifts-xlp/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-xlp 5 "${args[@]}"
python3 ab-sweep.py sweep-xlp/runs.tsv > sweep-xlp/summary.txt 2>&1; tail -3 sweep-xlp/summary.txt
echo done
} > measure-xlp.log 2>&1
