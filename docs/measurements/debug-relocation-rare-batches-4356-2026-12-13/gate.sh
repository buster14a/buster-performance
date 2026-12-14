#!/bin/bash
# gate.sh OUT ROUNDS VARIANT...: the gate's table (gate.c: foreign_debug_check_vector's ticks a call by size and
# pattern) by compiler-VARIANT on CPU 2, the variants' order turning each round. Each run takes the host's lock by
# itself and records the busiest processes and the load inside its hold.
set -uo pipefail
cd ~/buster-fast-bench/4356-claude || exit 1
D=$PWD
export EXCLUSIVE_OWNER=claude-4356 EXCLUSIVE_TITLE='GitHub issue #4356: debug relocation batches' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4356
L=$HOME/buster-fast-bench/exclusive.sh
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir "$out" || exit 1
n=${#variants[@]}
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        BUSTER_DEBUG_GATE=1 $L bash -c "{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > '$out/$v-$r.ps'; timeout -k 5 600 taskset -c 2 '$D/compiler-$v' test-foreign" > "$out/$v-$r.txt" 2> "$out/$v-$r.err"; echo "$v $r: $?" >> "$out/status.txt"
    done
done
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
