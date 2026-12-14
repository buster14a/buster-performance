#!/bin/bash
# pgosplit.sh NAME: the fused harness built with pgo.sh's profile of NAME (run pgo.sh NAME first) and its functions
# split by it: -fsplit-machine-functions with a section a function, so that the linker puts the hot parts together
# (bin/tape-NAME-split); and the same with the hot parts' functions aligned to 64 bytes (bin/tape-NAME-split64).
set -uo pipefail
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
name=$1
bin=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)
flags=(-march=znver5 -O3 -g -I"$W/src-$name" -fwrapv -funsigned-char -fno-strict-aliasing -Wall -fno-stack-protector -static -fprofile-use="$W/pgo-$name/merged.profdata" -fsplit-machine-functions -ffunction-sections)
"$bin/clang" "${flags[@]}" "$W/tape_main.c" "$W/src-$name/buster/compiler/c_tape.c" -o "$W/bin/tape-$name-split" 2>&1 | tail -3
"$bin/clang" "${flags[@]}" -falign-functions=64 "$W/tape_main.c" "$W/src-$name/buster/compiler/c_tape.c" -o "$W/bin/tape-$name-split64" 2>&1 | tail -3
ls -la "$W/bin/tape-$name-split" "$W/bin/tape-$name-split64"
for b in split split64; do
  echo "== $b: sections and the hot functions' places"
  readelf -S -W "$W/bin/tape-$name-$b" | grep -E " \.text" | cut -c1-90
  nm -n "$W/bin/tape-$name-$b" | grep -E " [tT] (tape_cc_expr|tape_cc_function|tape_cc_call|front_lex_text|tape_cc_expr\.cold|tape_cc_function\.cold)$"
done
