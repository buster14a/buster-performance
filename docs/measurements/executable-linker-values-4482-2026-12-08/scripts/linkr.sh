#!/bin/bash
# linkr.sh OUT ROUNDS VARIANT...: benchmark-executable's links by rf/compiler-VARIANT (dynamic PIEs, static
# executables, static PIEs and shared libraries of 1, 64, 2,000 and 180,000 workers, one lane), pinned to CPU 2, the
# variants' order turning each round, a hold of the lock a run. Logs in rf/OUT/MODE-VARIANT-ROUND.txt.
set -uo pipefail
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
cd rf || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"; rm -f "$out/done"
work=/dev/shm/claude-4482-rf
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for mode in dynamic static static-pie shared; do
            mkdir -p "$work"
            ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 "$D/compiler-$v" benchmark-executable --only $mode --directory "$work" > "$out/$mode-$v-$r.txt" 2>&1; echo "$v $mode $r: $?" >> "$out/status.txt"
            rm -rf "$work"
        done
    done
done
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
