#!/bin/bash
# gate.sh OUT ROUNDS VARIANT...: benchmark-unwind --writer at each of configs.sh's configurations by compiler-VARIANT,
# the variants' order turning each round. Run under the lock, on CPU 2.
set -uo pipefail
cd ~/buster-fast-bench/3454-unwind-claude-fable || exit 1
D=$PWD
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir -p "$out"
n=${#variants[@]}
./configs.sh > "$out/configs.txt"
date -u +%FT%TZ > "$out/start"
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        : > "$out/writer-$v-$r.txt"
        while read -r name options; do
            echo "config $name" >> "$out/writer-$v-$r.txt"
            taskset -c 2 "$D/compiler-$v" benchmark-unwind --writer $options >> "$out/writer-$v-$r.txt" 2>&1; echo "$v $name $r: $?" >> "$out/status.txt"
        done < "$out/configs.txt"
    done
done
date -u +%FT%TZ > "$out/end"
echo done > "$out/done"
