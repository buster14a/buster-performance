#!/bin/bash
# Compile the serial oracle first. Require three reported gangs at each width.
set -euo pipefail
out=$(realpath -m "$1")
mkdir -p "$out"
serial=(-O1 -fno-vectorize -fno-slp-vectorize -ffp-contract=off -fsanitize=undefined -fno-sanitize-recover=all)
clang "${serial[@]}" -DREF -c src/mixed.c -o "$out/check.o"
for w in 4 8 16 32 64; do
    for level in O0 O1 O2 O3 Os Oz Og; do
        for arch in x86-64-v4 znver5; do
            "$BUSTER" "-$level" "-march=$arch" "-DWIDTH=$w" --opt-strict --opt-verify --spmd-report \
                -ffp-contract=off -c src/mixed.c -o "$out/mixed.o" 2> "$out/mixed.log"
            test "$(grep -c " $w lanes$" "$out/mixed.log")" = 3
            clang -no-pie -fsanitize=undefined "$out/check.o" "$out/mixed.o" -lm -o "$out/mixed"
            printf '%s %s %s ' "$w" "$level" "$arch"
            "$out/mixed"
        done
    done
done
