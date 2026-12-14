#!/usr/bin/env bash
# The identifier table's first growth straight to 65,536 slots (grow4: #3950's tree with BUSTER_TAPE_IDENT_GROWN)
# against #3950's tree (eng8): eight placements; and a medium unit (eight glibc headers) by both builds, kernel cycles
# and page faults counted (a larger table's pages cleared). After measure-grow3.sh.
cd ~/buster-fast-bench/3743-claude-rad
export EXCLUSIVE_OWNER=claude-3743-rad EXCLUSIVE_TITLE="RAD Debugger compilation speed" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3743
{
until grep -qx "done" measure-grow3.log 2>/dev/null; do sleep 20; done
git -C repo worktree add --detach ../grow4 962a5c53f >/dev/null 2>&1
git -C grow4 apply "$PWD"/grow4-src.patch && git -C grow4 diff --stat | tail -1
./bp-build.sh grow4; tail -1 build-grow4.log
./bp-shifts.sh grow4; tail -1 shifts-grow4.log
args=()
for s in 0 528 1056 1584 2112 2640 3168 3696; do args+=("eng8@$s=shifts-eng8/compiler-$s" "grow4@$s=shifts-grow4/compiler-$s"); done
~/buster-fast-bench/exclusive.sh timeout -k 5 540 ./bp-ab.sh sweep-grow4 5 "${args[@]}"
python3 ab-sweep.py sweep-grow4/runs.tsv > sweep-grow4/summary.txt 2>&1; tail -2 sweep-grow4/summary.txt
mkdir -p medium && cp medium.c medium/
for c in eng8 grow4; do
    ~/buster-fast-bench/exclusive.sh taskset -c 2 perf stat -x, -r 40 -e cycles:u,cycles:k,instructions:u,page-faults,task-clock -o medium/perf-$c.txt ./$c/build/compiler --tape -c medium/medium.c -o /dev/shm/3743-medium-$c.o
    echo "medium $c $(grep -v '^#' medium/perf-$c.txt | awk -F, 'NF > 3 {printf "%s=%s ", $3, $1}')"
done
cmp /dev/shm/3743-medium-eng8.o /dev/shm/3743-medium-grow4.o && echo "medium objects SAME"
rm -f /dev/shm/3743-medium-*.o
echo done
} > measure-grow4.log 2>&1
