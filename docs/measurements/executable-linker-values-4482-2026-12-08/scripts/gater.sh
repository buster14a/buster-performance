#!/bin/bash
# gater.sh GATE ROUNDS NAME...: benchmark-executable --only references by each compiler-NAME and its four placements of
# executable_benchmark.c in turn, pinned to CPU 2, arenas' pages as an idle host's (BUSTER_TEST_HOST_BUSY=0), the
# compilers' order rotated every round, ROUNDS rounds, a hold of the lock a run. Logs in rf/GATE/NAME[sSHIFT]-ROUND.txt.
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
cd rf || exit 1
gate=$1; rounds=$2; shift 2
mkdir -p $gate && rm -f $gate/status
names=("$@")
date -u +%FT%TZ > $gate/start
for round in $(seq 1 $rounds); do
    for s in "" s64 s448 s1024 s2560; do
        for i in $(seq 0 $((${#names[@]} - 1))); do
            c=${names[$(((i + round) % ${#names[@]}))]}
            [ -x ./compiler-$c$s ] || continue
            ~/buster-fast-bench/exclusive.sh timeout -k 5 120 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ./compiler-$c$s benchmark-executable --only references > $gate/$c$s-$round.txt 2>&1
            echo "$c$s $round exit $?" >> $gate/log
        done
    done
done
date -u +%FT%TZ > $gate/end
echo done > $gate/status
