#!/usr/bin/env bash
# The engine's inert runs (eng10: main 962a5c53f with eng1-src.patch) against main (dname0, whose sources are main's):
# eight placements of each, after measure-xl2.sh is done.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -q '^done' ../measure-xl2.log 2>/dev/null; do sleep 20; done
echo "dname0 against main's sources: $(git -C dname0 diff 962a5c53f -- src | wc -l) diff lines"
./bp-shifts.sh eng10; tail -1 shifts-eng10.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("main@$s=shifts-dname0/compiler-$s" "eng@$s=shifts-eng10/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-eng10 5 "${args[@]}"
python3 ab-sweep.py sweep-eng10/runs.tsv > sweep-eng10/summary.txt 2>&1; tail -3 sweep-eng10/summary.txt
echo done
} > measure-eng10.log 2>&1
