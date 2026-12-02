#!/usr/bin/env bash
# xlns (xl without the X-macro entries' masked scan: its gathers left unreached) against dr1 and xl: eight placements.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
git -C repo worktree add --detach ../xlns fd2663b8f >/dev/null 2>&1
git -C xlns apply "$PWD"/zyd/xlns-full.patch && git -C xlns diff --stat | tail -1
./bp-build.sh xlns; tail -1 build-xlns.log
./bp-shifts.sh xlns; tail -1 shifts-xlns.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("dr1@$s=shifts-dr1/compiler-$s" "xlns@$s=shifts-xlns/compiler-$s" "xl@$s=shifts-xl/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 900 ./bp-ab2.sh sweep-xlns 5 "${args[@]}"
python3 ab-sweep.py sweep-xlns/runs.tsv > sweep-xlns/summary.txt 2>&1; tail -4 sweep-xlns/summary.txt
echo done
} > measure-xlns.log 2>&1
