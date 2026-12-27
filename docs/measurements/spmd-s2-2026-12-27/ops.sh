#!/bin/bash
# Exercise both the vector loops and the ordinary FENV_ACCESS functions.
set -euo pipefail
out=$(realpath -m "$1")
base=$(realpath "$2")/src/samples/compiler/opt/spmd
mkdir -p "$out"
serial=(-O1 -fno-vectorize -fno-slp-vectorize -ffp-contract=off -frounding-math -fsanitize=undefined -fno-sanitize-recover=all)
clang "${serial[@]}" -DBUSTER_ORACLE=1 -c "$base/ops.c" -o "$out/serial.o"
clang "${serial[@]}" -c "$base/ops_check.c" -o "$out/check.o"
for level in O0 O1 O2 O3 Os Oz Og; do
    for arch in x86-64-v4 znver5; do
        "$BUSTER" "-$level" "-march=$arch" --opt-verify --spmd-report \
            -I"$(clang -print-resource-dir)/include" -c "$base/ops.c" -o "$out/ops.o" 2> "$out/ops.log"
        test "$(grep -c ' lanes$' "$out/ops.log")" = 9
        widths=$(awk '/ lanes$/ {print $(NF-1)}' "$out/ops.log" | paste -sd, -)
        clang -no-pie -fsanitize=undefined "$out/serial.o" "$out/check.o" "$out/ops.o" -lm -o "$out/ops"
        "$out/ops"
        printf '%s %s widths %s, arithmetic, memory and four rounding modes PASS\n' "$level" "$arch" "$widths"
    done
done
