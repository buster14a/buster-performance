#!/bin/bash
set -euo pipefail
out=$(realpath -m "$1")
shift
if test "$#" = 0; then set -- O0 O2 O1 O3 Os Oz Og; fi
mkdir -p "$out"
clang -O1 -fno-vectorize -fno-slp-vectorize -fno-sanitize-recover=all -fsanitize=undefined \
    -DREF -c src/reloads.c -o "$out/serial.o"
for level in "$@"; do
    for arch in x86-64-v4 znver5; do
        for width in 4 8 16 32 64; do
            printf '%s %s %s ' "$width" "$arch" "$level"
            "$BUSTER" "-$level" "-march=$arch" "-DWIDTH=$width" --opt-verify --spmd-report --opt-strict \
                -I"$(clang -print-resource-dir)/include" -c src/reloads.c -o "$out/test.o" 2> "$out/compile.log"
            test "$(grep -c " $width lanes$" "$out/compile.log")" = 8
            clang -no-pie -fsanitize=undefined "$out/serial.o" "$out/test.o" -lm -o "$out/test"
            "$out/test"
        done
    done
done
