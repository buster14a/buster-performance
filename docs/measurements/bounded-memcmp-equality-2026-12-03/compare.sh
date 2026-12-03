#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
mkdir -p "${OUTPUT_DIR:?set OUTPUT_DIR}"
cd "$OUTPUT_DIR"
: "${BASE:?set BASE}" "${HEAD_COMPILER:?set HEAD_COMPILER}" "${CLANG:?set CLANG}"
for name in git first order git-tier0 cpu cpu-first sqlite; do
    case $name in
        git|first|order|git-tier0)
            early=0; order=0
            [[ $name != first ]] || early=1
            [[ $name != order ]] || order=1
            "$CLANG" -O2 -I"$GIT_SOURCE" -I"$ZLIB_SOURCE" -DNO_OPENSSL "-DEARLY=$early" "-DGIT_ORDER=$order" -c "$src/git-driver.c" -o "$name-driver.o"
            args=("${GIT_OBJECT_IDS:?set GIT_OBJECT_IDS}"); libs=();;
        cpu|cpu-first)
            first=0; [[ $name != cpu-first ]] || first=1
            "$CLANG" -O2 "-DFIRST=$first" -c "$src/cpu-driver.c" -o "$name-driver.o"
            args=(); libs=();;
        sqlite)
            "$CLANG" -O2 -I"$BUSTER_FROZEN_CORPUS/sqlite" -c "$src/sqlite-uri.c" -o sqlite-driver.o
            args=(); libs=(-lm -ldl -lpthread);;
    esac
    for side in base head; do
        bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
        bash "$src/workload.sh" "$bin" "$name" "$name-$side.o"
        "$CLANG" -no-pie "$name-driver.o" "$name-$side.o" "${libs[@]}" -o "$name-$side"
        "./$name-$side" "${args[@]}" > "$name-$side.output"
    done
    cmp "$name-base.output" "$name-head.output"
done
cmp order-base.o order-head.o
