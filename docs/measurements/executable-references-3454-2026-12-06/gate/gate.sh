#!/bin/bash
# gate.sh OUT ROUNDS VARIANT...: benchmark-executable's links by compiler-VARIANT (dynamic PIEs, static executables,
# static PIEs and shared libraries of 1, 64, 2,000 and 180,000 workers, one lane), the variants' order turning each
# round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3454-reference-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
work=/dev/shm/claude-fable-3454-reference
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        for mode in dynamic static static-pie shared; do
            rm -rf "$work"; mkdir -p "$work"
            taskset -c 2 "$D/compiler-$v" benchmark-executable --only $mode --directory "$work" > "$out/$mode-$v-$r.txt" 2>&1; echo "$v $mode $r: $?" >> "$out/status.txt"
        done
    done
done
rm -rf "$work"
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
