#!/bin/bash
# pgo.sh NAME: the fused harness built with a profile of its own compile of sqlite3.c (instrumented build, three
# training compiles, -fprofile-use), as bin/tape-NAME-pgo. A diagnostic of what placement and inlining by profile give.
set -euo pipefail
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
bin=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)
flags=(-march=znver5 -O3 -g -I"$W/src-$name" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -static)
rm -rf "$W/pgo-$name"; mkdir -p "$W/pgo-$name"
"$bin/clang" "${flags[@]}" -fprofile-generate="$W/pgo-$name" "$W/tape_main.c" "$W/src-$name/buster/compiler/c_tape.c" -o "$W/bin/tape-$name-gen"
./run.sh $name-gen --repeat 3 -o /dev/shm/3743-int-pgo.o > /dev/null 2>&1
"$(command -v llvm-profdata-23 || command -v llvm-profdata)" merge -o "$W/pgo-$name/merged.profdata" "$W/pgo-$name"
"$bin/clang" "${flags[@]}" -fprofile-use="$W/pgo-$name/merged.profdata" "$W/tape_main.c" "$W/src-$name/buster/compiler/c_tape.c" -o "$W/bin/tape-$name-pgo"
rm -f /dev/shm/3743-int-pgo.o
ls -la "$W/bin/tape-$name-pgo"
