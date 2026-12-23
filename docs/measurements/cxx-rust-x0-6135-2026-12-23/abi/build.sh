#!/bin/bash
# Builds the programs that write objects through the engine's encoder. usage: build.sh ENGINE_TREE OUT
here=$(cd "$(dirname "$0")" && pwd)
: "${CLANG:=clang}"
host="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni"
for p in cases many; do
    [ -f "$here/$p.c" ] && $CLANG $host -O1 -g -fno-strict-aliasing -w -I"$1/src" -I"$here" "$here/$p.c" -o "$2/abi-$p" -lm &
done
wait
