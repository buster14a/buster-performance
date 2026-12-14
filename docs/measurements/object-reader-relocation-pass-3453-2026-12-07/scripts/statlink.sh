#!/bin/bash
# statlink.sh NAME COMPILER...: perf stat (page faults, user and kernel cycles, instructions) of 200 link-foreign links of
# gcdir's objects by each compiler, pinned to CPU 2, twice each in turn, a hold of the lock a run.
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; shift
mkdir -p perflink-p1
for round in 1 2; do
    for c in "$@"; do
        ~/buster-fast-bench/exclusive.sh timeout -k 5 120 taskset -c 2 perf stat -e page-faults,cycles:u,cycles:k,instructions:u -- ./perflink-p1/links.sh $c perflink-p1 > statlink-$name-$c-$round.txt 2>&1
    done
done
echo done > statlink-$name.status
