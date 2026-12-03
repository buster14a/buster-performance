#!/usr/bin/env bash
set -euo pipefail
root=$(cd "$(dirname "$0")" && pwd)
: "${CLANG:?set CLANG}" "${BASE:?set BASE}" "${HEAD_COMPILER:?set HEAD_COMPILER}" "${LUA_SRC:?set LUA_SRC}" "${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}"
mkdir -p "${OUTPUT_DIR:?set OUTPUT_DIR}"; cd "$OUTPUT_DIR"; export INPUTS="$PWD"
"$CLANG" -O2 "$root/generate.c" -o generate
"$CLANG" -O2 "$root/compare-elf.c" -o compare-elf
"$CLANG" -O2 -c "$root/data-driver.c" -o data-driver.o
"$CLANG" -O2 -I"$LUA_SRC" -c "$root/lua-api.c" -o lua-api-driver.o
for n in repeated unique colliding; do ./generate "$n" > "$n.c"; done
for side in base head; do
    bin=$BASE; [[ $side != head ]] || bin=$HEAD_COMPILER
    for n in sqlite sqlite-debug sqlite-memdebug repeated unique colliding; do
        bash "$root/workload.sh" "$bin" "$n" "$PWD/$n-$side.o"
        if [[ $n != sqlite* ]]; then
            readelf -p .comment "$n-$side.o" | grep -Fq 'buster tape'
            "$CLANG" -no-pie data-driver.o "$n-$side.o" -o "$n-$side"
            "./$n-$side" "$n" > "$n-$side.output"
        fi
    done
    objects=()
    for f in "$LUA_SRC"/*.c; do
        n=${f##*/}; n=${n%.c}; [[ $n != luac ]] || continue
        bash "$root/workload.sh" "$bin" "lua-$n" "$PWD/lua-$n-$side.o"
        [[ $n == lua ]] || objects+=("lua-$n-$side.o")
    done
    "$CLANG" -no-pie lua-api-driver.o "${objects[@]}" -lm -ldl -o "api-$side"
    "./api-$side" > "api-$side.output"
    "$CLANG" -no-pie "lua-lua-$side.o" "${objects[@]}" -lm -ldl -o "lua-cli-$side"
    if [[ -n ${LUA_TEST_ARCHIVE:-} ]]; then
        mkdir -p "suite-$side"
        tar -xzf "$LUA_TEST_ARCHIVE" -C "suite-$side" --strip-components=1
        ( cd "suite-$side"; "../lua-cli-$side" -e '_U=true' all.lua > "../suite-$side.log" )
        grep -Fq 'final OK !!!' "suite-$side.log"
    fi
done
for n in repeated unique colliding api; do cmp "$n-base.output" "$n-head.output"; cat "$n-head.output"; done
for b in *-base.o; do n=${b%-base.o}; ./compare-elf "$n" "$b" "$n-head.o" || exit; done > observed.tsv
cmp "$root/objects.tsv" observed.tsv
