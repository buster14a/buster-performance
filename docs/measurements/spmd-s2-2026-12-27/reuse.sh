#!/bin/bash
set -euo pipefail
out=$(realpath -m "$1")
src=$(realpath "$2/src/samples/compiler/opt/spmd/reuse.c")
mkdir -p "$out"
clang -O1 -fno-vectorize -fno-slp-vectorize -ffp-contract=off -fsanitize=undefined \
    -fno-sanitize-recover=all -DBUSTER_ORACLE=1 -c "$src" -o "$out/check.o"
check() {
    local target=$1 opt=$2 width=$3 contract=$4 expect=$5 rc=0
    "$BUSTER" "-$opt" "-march=$target" "-ffp-contract=$contract" "-DBUSTER_WIDTH=$width" \
        --spmd-report --opt-strict --opt-verify -c "$src" -o "$out/unit.o" 2>"$out/compile.log"
    test "$(grep -c " $width lanes$" "$out/compile.log")" = 2
    clang -no-pie -fsanitize=undefined -fno-sanitize-recover=all "$out/check.o" "$out/unit.o" -lm -o "$out/unit"
    "$out/unit" || rc=$?
    printf '%s %s %s %s %d\n' "$target" "$opt" "$width" "$contract" "$rc"
    test "$rc" = "$expect"
}
if test "${3:-}" = before; then
    check x86-64-v4 O2 16 off 1
    check x86-64-v4 O2 16 fast 3
else
    for target in x86-64-v4 znver5; do
        for opt in O0 O1 O2 O3 Og Os Oz; do
            for width in 4 8 16 32 64; do
                for contract in off on fast; do
                    check "$target" "$opt" "$width" "$contract" 0
                done
            done
        done
    done
fi
