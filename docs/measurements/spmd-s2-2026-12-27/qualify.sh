#!/bin/bash
# Extra native checks on the two S2 targets. No timings.
set -euo pipefail
out=$(realpath -m "$1")
base=$(realpath "$2")/src/samples/compiler/opt/spmd
mkdir -p "$out"
serial=(-O1 -fno-vectorize -fno-slp-vectorize -ffp-contract=off -fsanitize=undefined -fno-sanitize-recover=all)
for w in 4 8 16 32 64; do
    sed "s/_Gang(16)/_Gang($w)/g" "$base/reduce.c" > "$out/reduce.c"
    sed -e "s/#define BUSTER_LANES 16/#define BUSTER_LANES $w/" -e 's/n <= 33/n <= 257/' \
        "$base/reduce_check.c" > "$out/check.c"
    clang "${serial[@]}" -c "$out/check.c" -o "$out/check.o"
    if test "$w" = 16; then
        clang "${serial[@]}" -D_Foreach=for '-D_Gang(...)=' '-D_Reduce(...)=' \
            "$out/reduce.c" "$out/check.o" -lm -o "$out/control"
        if "$out/control" > "$out/control.log"; then
            echo "The scalar control unexpectedly passed the tree test." >&2
            exit 1
        fi
        grep 'FAIL cancel' "$out/control.log" >/dev/null
        printf 'Serial control at 16 lanes, expected mismatches, including cancellation. '
        tail -n 1 "$out/control.log"
    fi
    for level in O0 O1 O2 O3 Os Oz Og; do
        for arch in x86-64-v4 znver5; do
            "$BUSTER" "-$level" "-march=$arch" --opt-verify --spmd-report -ffp-contract=off \
                -c "$out/reduce.c" -o "$out/reduce.o" 2> "$out/widths.log"
            test "$(grep -c " $w lanes$" "$out/widths.log")" = 8
            clang -no-pie -fsanitize=undefined "$out/check.o" "$out/reduce.o" -lm -o "$out/tree"
            printf '%s %s %s ' "$w" "$arch" "$level"
            "$out/tree"
        done
    done
done
for arch in x86-64-v4 znver5; do
    "$BUSTER" -O2 "-march=$arch" --opt-strict --opt-verify --spmd-report -c src/folds.c \
        -I"$(clang -print-resource-dir)/include" -o "$out/folds.o" 2> "$out/folds.log"
    clang -no-pie "${serial[@]}" -DREF src/folds.c src/folds_check.c "$out/folds.o" -o "$out/folds"
    printf '%s ' "$arch"
    "$out/folds"
done
