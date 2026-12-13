#!/bin/bash
# qcmp.sh OUT ROUNDS MODE VARIANT...: benchmark-executable --only MODE by rf/compiler-VARIANT, pinned to CPU 2, the
# variants' order turning each round, a hold of the lock a run. Logs in rf/OUT/MODE-VARIANT-ROUND.txt.
set -uo pipefail
cd ~/buster-fast-bench/4480-claude/rf || exit 1
out=$1; rounds=$2; mode=$3; shift 3
variants=("$@"); n=${#variants[@]}
export EXCLUSIVE_OWNER=claude-4480 EXCLUSIVE_TITLE='GitHub issue #4480' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4480
mkdir -p "$out"; rm -f "$out/done"
work=/dev/shm/claude-4480-q
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        mkdir -p "$work"
        ~/buster-fast-bench/exclusive.sh timeout -k 5 300 env BUSTER_TEST_HOST_BUSY=0 taskset -c 2 ./compiler-$v benchmark-executable --only $mode --directory "$work" > "$out/$mode-$v-$r.txt" 2>&1; echo "$v $mode $r: $?" >> "$out/status.txt"
        rm -rf "$work"
    done
done
echo done > "$out/done"
