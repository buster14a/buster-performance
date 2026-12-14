#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")"
source ./settings.sh
workload=$1 order=$2 rounds=$3
shift 3
variants=("$@")
out=$PWD/ibs/$workload/o$order
mkdir -p "$out"
snapshot_load
for ((round=0;round<rounds;round++)); do
    for ((i=0;i<${#variants[@]};i++)); do
        v=${variants[(i + round) % ${#variants[@]}]}
        binary=$PWD/exe/lua-$v-o$order
        sample=$out/r$round-$v
        (cd "$INPUTS/lua" && taskset -c "$BENCH_CPU" setarch "$(uname -m)" -R perf record -q --raw-samples \
            -e ibs_fetch/swfilt=1,rand_en=1/u -c 16000 -o "$sample.data" -- "$binary" "$workload.lua" > "$sample.out")
        cmp "$sample.out" "$INPUTS/ref/$workload-clang0.out"
        rm "$sample.out"
    done
done
snapshot_load
