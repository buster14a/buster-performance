#!/bin/bash
# gateb.sh NAME ROUNDS COMPILER...: benchmark-bind --functions 2000, pinned to CPU 2, arenas' pages as an idle host's
# (BUSTER_TEST_HOST_BUSY=0), each compiler-COMPILER and its four placements of bind_benchmark.c taking turns, the
# compilers' order rotated every round, ROUNDS rounds, a hold of the lock a run. Into bind/gate-NAME/COMPILER[sSHIFT]-ROUND.log.
mkdir -p ~/buster-fast-bench/3453-claude-epic/bind
cd ~/buster-fast-bench/3453-claude-epic/bind || exit 1
export EXCLUSIVE_OWNER=claude-epic-3453 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
name=$1; rounds=$2; shift 2
mkdir -p gate-$name; rm -f gate-$name.status
compilers=("$@")
for round in $(seq 1 $rounds); do
    for s in "" s64 s448 s1024 s2560; do
        for i in $(seq 0 $((${#compilers[@]} - 1))); do
            c=${compilers[$(((i + round) % ${#compilers[@]}))]}
            ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ../compiler-$c$s benchmark-bind --functions 2000 > gate-$name/$c$s-$round.log 2>&1
            echo "$c$s $round $?" >> gate-$name.status
        done
    done
done
echo done >> gate-$name.status
