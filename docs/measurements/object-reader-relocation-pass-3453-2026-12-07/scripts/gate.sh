#!/bin/bash
# gate.sh NAME BASE HEAD ROUNDS [ARGS...]: benchmark-import whole (or with ARGS), pinned to CPU 2, arenas' pages as an
# idle host's (BUSTER_TEST_HOST_BUSY=0), the Release builds of BASE and HEAD and each's four placements of
# import_benchmark.c taking turns, the order of the two swapped every round, ROUNDS rounds, a hold of the lock a run.
# Into gate-NAME/COMPILER-ROUND.log. PLACES overrides the placements ("" s64 ...).
cd ~/buster-fast-bench/3453-claude-epic || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; base=$2; head=$3; rounds=$4; shift 4
mkdir -p gate-$name; rm -f gate-$name.status
places=${PLACES-"plain s64 s448 s1024 s2560"}
for round in $(seq 1 $rounds); do
    for s in $places; do
        [ "$s" = plain ] && s=""
        if [ $((round % 2)) -eq 1 ]; then pair="$base $head"; else pair="$head $base"; fi
        for c in $pair; do
            (cd tree-base && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$c$s benchmark-import "$@") > gate-$name/$c$s-$round.log 2>&1
            echo "$c$s $round $?" >> gate-$name.status
        done
    done
done
echo done >> gate-$name.status
