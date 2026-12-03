#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
set -euo pipefail

# Run in a scratch directory with the two compilers and LLVM 23.1.4 available.
baseline=$(realpath "${1:?path to baseline compiler}")
candidate=$(realpath "${2:?path to candidate compiler}")
sqlite=$(realpath "${3:?SQLite amalgamation directory}")
speedtest=$(realpath "${4:?path to pinned speedtest1.c}")
here=$(cd "$(dirname "$0")" && pwd)
printf '%s  %s\n' \
    0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" \
    b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675 "$speedtest" | sha256sum --check
flags=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
clang -O2 -c "$here/varints.c" -o driver.o
cat > speedtest-unity.c <<'C'
#include "sqlite3.c"
#define randomFunc speedtest1_randomFunc
#include "speedtest1.c"
C
build() {
    local name=$1 compiler=$2
    "$compiler" --tier1 --lanes 1 -march=x86-64 "${flags[@]}" -c "$sqlite/sqlite3.c" -o "$name.o"
    llvm-objcopy --globalize-symbol=sqlite3GetVarint "$name.o" "$name-export.o"
    clang -static driver.o "$name-export.o" -lm -o "$name"
    "./$name" verify
    objdump -d -M intel --disassemble=sqlite3GetVarint "$name.o" > "$name.asm"
    "$compiler" --tier1 --lanes 1 -march=x86-64 -I"$sqlite" -I"$(dirname "$speedtest")" "${flags[@]}" -c speedtest-unity.c -o "speed-$name.o"
    clang -static "speed-$name.o" -lm -o "speed-$name"
}
build base "$baseline"
build changed "$candidate"
clang -O0 -I"$sqlite" -I"$(dirname "$speedtest")" "${flags[@]}" -c speedtest-unity.c -o speed-clang.o
clang -static speed-clang.o -lm -o speed-clang
for name in base changed clang; do
    "./speed-$name" --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify "$name-mix.db" > "speed-$name.txt"
    grep -Fx 'Verification Hash: 1248168 a7fa3957840af6d608d53fcdd57a125b35385b9d1e813739' "speed-$name.txt"
done
for mode in short mixed long nine; do
    "./base" "$mode" > "base-$mode.txt"
    "./changed" "$mode" > "changed-$mode.txt"
    cmp "base-$mode.txt" "changed-$mode.txt"
done
