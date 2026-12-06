#!/bin/bash
# Usage: run.sh OUT UNIT... ; builds gate-<unit> for each unit with the pinned clang and runs 3 rounds of both placements on CPU 2.
set -eu
cd "$(dirname "$0")"
CLANG=$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
out=$1; shift
mkdir -p "$out"
for unit in "$@"; do
    "$CLANG" -O3 -march=native -fwrapv -funsigned-char -fno-strict-aliasing -DUNIT="\"$PWD/emission_metadata.$unit.c\"" -o "gate-$unit" ${GATE_SOURCE:-gate.c}
    sha256sum "gate-$unit" >> "$out/sha256.txt"
done
for round in 1 2 3; do
    for unit in "$@"; do
        for placement in slack guard; do
            taskset -c 2 "./gate-$unit" $placement > "$out/$unit-$placement-$round.tsv"
        done
    done
done
echo done > "$out/status"
