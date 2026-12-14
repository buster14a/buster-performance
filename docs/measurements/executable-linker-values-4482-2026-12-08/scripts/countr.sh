#!/bin/bash
# countr.sh OUT ROUNDS VARIANT...: perf stat instructions:u and cycles:u of benchmark-executable --only MODE by
# rf/compiler-VARIANT, for the four link modes, pinned to CPU 2, a hold of the lock a run. Logs in rf/OUT.
set -uo pipefail
cd ~/buster-fast-bench/4482-claude || exit 1
. ./env.sh
cd rf || exit 1
D=$PWD; out=$D/$1; rounds=$2; shift 2
mkdir -p "$out"; rm -f "$out/done"
work=/dev/shm/claude-4482-rf
for ((r = 0; r < rounds; r++)); do
    for v in "$@"; do
        for mode in dynamic static static-pie shared; do
            mkdir -p "$work"
            ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 perf stat -x, -o "$out/$mode-$v-$r.perf" -e instructions:u,cycles:u taskset -c 2 "$D/compiler-$v" benchmark-executable --only $mode --directory "$work" > "$out/$mode-$v-$r.txt" 2>&1; echo "$v $mode $r: $?" >> "$out/status.txt"
            rm -rf "$work"
        done
    done
done
echo done > "$out/done"
