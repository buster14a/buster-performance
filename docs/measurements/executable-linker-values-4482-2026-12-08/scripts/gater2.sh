#!/bin/bash
# gater2.sh GATE ROUNDS NAME...: gater.sh at the placements PLACES (default: 16, 32 and 48 bytes).
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
cd rf || exit 1
gate=$1; rounds=$2; shift 2
mkdir -p $gate && rm -f $gate/status
names=("$@")
date -u +%FT%TZ > $gate/start
for round in $(seq 1 $rounds); do
    for s in ${PLACES:-s16 s32 s48}; do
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
