#!/bin/bash
# gate0.sh OUT ROUNDS VARIANT...: benchmark-debug's default shape at each rows-per-function count, the variants' order
# turning each round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3454-debug-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
n=${#variants[@]}
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        : > "$out/debug-$v-plain-$r.txt"
        for rows in 1 2 3 4 5 6 7 8 9 10 11 12 13 15 16 17 31 32 33 63 64 65 127 128 129 256 1024; do
            functions=$((65536 / rows))
            echo "rows $rows" >> "$out/debug-$v-plain-$r.txt"
            taskset -c 2 "$D/compiler-$v" benchmark-debug --functions $functions --rows $rows >> "$out/debug-$v-plain-$r.txt" 2>&1; echo "$v plain $rows $r: $?" >> "$out/status.txt"
        done
    done
done
echo done > "$out/done"
