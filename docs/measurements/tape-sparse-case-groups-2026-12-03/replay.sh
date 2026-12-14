#!/usr/bin/env bash
set -euo pipefail
src=$(cd "$(dirname "$0")" && pwd)
out=${OUTPUT_DIR:?set OUTPUT_DIR to a new working directory}
mkdir -p "$out"
cd "$out"
: "${BASE:?set BASE}" "${HEAD_COMPILER:?set HEAD_COMPILER}" "${CLANG:?set CLANG}"
lua=${BUSTER_LUA_SOURCE:?set BUSTER_LUA_SOURCE}
corpus=${BUSTER_FROZEN_CORPUS:?set BUSTER_FROZEN_CORPUS}
export GENERATED_SOURCE="$PWD/generated.c"
"$CLANG" -O2 "$src/generate.c" -o generate
./generate > "$GENERATED_SOURCE"
mkdir -p lua-common
for f in "$lua"/*.c; do
    name=$(basename "$f" .c)
    case $name in llex|lua|luac) continue;; esac
    "$CLANG" -std=gnu17 -O2 -c "$f" -o "lua-common/$name.o"
done
ar rcs lua-common.a lua-common/*.o
"$CLANG" -O2 -I"$lua" -c "$src/lua-parse.c" -o lua-driver.o
"$CLANG" -O2 -I"$corpus/sqlite" -c "$src/sql-json.c" -o sqlite-driver.o
"$CLANG" -O2 -I"$lua" -c "$lua/lua.c" -o lua-main.o
for name in groups generated; do
    "$CLANG" -O2 -c "$src/$name-driver.c" -o "$name-driver.o"
done
for name in classify early control; do
    early=0; control=0
    case $name in early) early=1;; control) control=1;; esac
    "$CLANG" -O2 "-DEARLY=$early" "-DCONTROL=$control" -c "$src/classify-driver.c" -o "$name-driver.o"
done
for side in base head; do
    bin=$BASE
    if [[ $side == head ]]; then bin=$HEAD_COMPILER; fi
    for name in lua sqlite groups generated classify early control; do
        bash "$src/compile-real.sh" "$bin" "$name" "$name-$side.o"
        libs=()
        case $name in lua) libs=(lua-common.a -lm -ldl);; sqlite) libs=(-lm -ldl -lpthread);; esac
        "$CLANG" -no-pie "$name-driver.o" "$name-$side.o" "${libs[@]}" -o "$name-$side"
        "./$name-$side" > "$name-$side.output"
    done
    "$CLANG" -no-pie lua-main.o "lua-$side.o" lua-common.a -lm -ldl -o "lua-cli-$side"
    if [[ -n ${LUA_TEST_ARCHIVE:-} ]]; then
        mkdir -p "suite-$side"
        tar -xzf "$LUA_TEST_ARCHIVE" -C "suite-$side" --strip-components=1
        (cd "suite-$side" && "../lua-cli-$side" -e '_U=true' all.lua > "../suite-$side.log")
        grep -Fq 'final OK !!!' "suite-$side.log"
    fi
done
for name in lua sqlite groups generated classify early control; do
    cmp "$name-base.output" "$name-head.output"
    grep -Fxq "$(cat "$name-base.output")" "$src/results.txt"
done
sha256sum -c "$src/objects.sha256"
