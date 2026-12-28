#!/bin/bash
set -euo pipefail
out=$(realpath -m "$1")
mkdir -p "$out"
for step in 1 2; do
    for wide in 0 1; do
        clang -O1 -fno-vectorize -fno-slp-vectorize -fsanitize=undefined -fno-sanitize-recover=all \
            -DSTEP=$step -DWIDE=$wide -c src/fallback_check.c -o "$out/check-$step-$wide.o"
    done
done
for opt in O0 O1 O2 O3 Os Oz Og; do
    for first in 0 1; do
        for step in 1 2; do
            for force in 0 1 2; do
                status=0
                "$BUSTER" "-$opt" -march=znver5 --opt-verify --spmd-report --spmd-lanes=8 \
                    -DFIRST=$first -DSTEP=$step -DFORCE=$force -c src/fallback.c -o "$out/unit.o" \
                    >"$out/log" 2>&1 || status=$?
                if test "$step" = 2 && test "$force" != 0; then
                    test "$status" = 1
                    grep -q '_Foreach, .*unsupported indexed memory access' "$out/log"
                    mode=refused
                else
                    test "$status" = 0
                    wide=1
                    mode=vector
                    if test "$step" = 2 || { test "$opt" = O0 && test "$force" = 0; }; then
                        wide=0
                        mode=serial
                        test "$(grep -c '1 lane (serial)' "$out/log")" = 2
                    else
                        test "$(grep -c ' 8 lanes$' "$out/log")" = 2
                    fi
                    clang -no-pie -fsanitize=undefined "$out/check-$step-$wide.o" "$out/unit.o" -lm -o "$out/test"
                    "$out/test"
                fi
                echo "$opt $first $step $force $mode"
            done
        done
    done
done
