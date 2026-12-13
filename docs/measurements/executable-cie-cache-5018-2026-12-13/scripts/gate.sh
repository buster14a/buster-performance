#!/bin/bash
# gate.sh GATE ROUNDS ONLY NAME...: benchmark-executable --only ONLY by each bin/NAME and its four placements of
# executable_benchmark.c in turn, pinned to CPU 2, arenas' pages as an idle host's (BUSTER_TEST_HOST_BUSY=0), the
# compilers' order rotated every round, a hold of the lock a run. PLACEMENTS overrides the placements (" " for the
# plain build alone). Logs in GATE/NAME[sSHIFT]-ROUND.txt.
cd ~/buster-fast-bench/5018-claude || exit 1
gate=$1; rounds=$2; only=$3; shift 3
export EXCLUSIVE_OWNER=claude-5018 EXCLUSIVE_TITLE="buster#5018 CIE cache" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5018
mkdir -p $gate && rm -f $gate/status
names=("$@")
for round in $(seq 1 $rounds); do
    for s in ${PLACEMENTS:-"" s64 s448 s1024 s2560}; do
        for i in $(seq 0 $((${#names[@]} - 1))); do
            c=${names[$(((i + round) % ${#names[@]}))]}
            [ -x bin/$c$s ] || continue
            ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 bin/$c$s benchmark-executable --only $only ${ARGS:-} > $gate/$c$s-$round.txt 2>&1
            echo "$c$s $round exit $?" >> $gate/log
        done
    done
done
echo done > $gate/status
