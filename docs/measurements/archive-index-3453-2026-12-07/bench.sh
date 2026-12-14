#!/bin/bash
# bench.sh OUT ROUNDS VARIANT...: benchmark-import by compiler-VARIANT on CPU 2, the variants' order turning each
# round; each run takes the host's lock by itself. Its archive rows are import_archive's paths on this system's
# archives, read whole.
set -uo pipefail
cd ~/buster-fast-bench/3453-index-claude-fable || exit 1
D=$PWD
export EXCLUSIVE_OWNER=claude-fable-3453 EXCLUSIVE_TITLE='lazy archive index' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3453
L=$HOME/buster-fast-bench/exclusive.sh
out=$D/$1; rounds=$2; shift 2
variants=("$@")
mkdir "$out" || exit 1
n=${#variants[@]}
for ((r = 0; r < rounds; r++)); do
    for ((k = 0; k < n; k++)); do
        v=${variants[$(((k + r) % n))]}
        $L taskset -c 2 "$D/compiler-$v" benchmark-import > "$out/$v-$r.txt" 2>&1; echo "$v $r: $?" >> "$out/status.txt"
    done
done
echo done > "$out/done"
