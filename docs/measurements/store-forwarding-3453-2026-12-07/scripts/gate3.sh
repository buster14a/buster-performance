#!/bin/bash
# gate3.sh NAME BASE HEAD ROUNDS: gate.sh with the arenas' pages as an idle host's (BUSTER_TEST_HOST_BUSY=0) in every
# run: benchmark-import whole, pinned to CPU 2, the Release builds of BASE and HEAD and each's four placements of
# import_benchmark.c taking turns, ROUNDS rounds, a hold of the lock a run. Into gate-NAME/COMPILER-ROUND.log.
cd ~/buster-fast-bench/3453-index-claude-fable/obj || exit 1
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='one object reader' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; base=$2; head=$3; rounds=$4
mkdir -p gate-$name; rm -f gate-$name.status
for round in $(seq 1 $rounds); do
    for s in "" s64 s448 s1024 s2560; do
        for c in $base $head; do
            (cd ../tree-o4 && ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$c$s benchmark-import) > gate-$name/$c$s-$round.log 2>&1
            echo "$c$s $round $?" >> gate-$name.status
        done
    done
done
echo done >> gate-$name.status
