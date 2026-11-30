#!/bin/bash
# #3826: speedtest1 by main's and the candidate's Tier 1 compilers at znver5 (#1189's flags), each with the loop
# vectorizer (vec, the default) and without it (novec, --tier1-passes=-vectorize), each linked by clang after a pad
# object 0 to 112 bytes past a 128-byte boundary: 8 placements. The candidate's objects compile with --verify too.
# Usage: build.sh BASE CAND INPUTS OUT   (INPUTS: sqlite/ with sqlite3.c, and speedtest1.c)
set -euo pipefail
base=$(realpath "$1"); cand=$(realpath "$2"); in=$(cd "$3" && pwd); out=$4; mkdir -p "$out/bin"; cd "$out"
common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=znver5 -c --tier1-report)
defines=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE)
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > speedtest1-unity.c
for who in base cand; do
  cc=$base; [ $who = cand ] && cc=$cand
  for side in vec novec; do
    extra=(); [ $side = novec ] && extra=(--tier1-passes=-vectorize)
    [ $who = cand ] && extra+=(--verify)
    "$cc" "${common[@]}" "${extra[@]}" "${defines[@]}" -I"$in/sqlite" -I"$in" speedtest1-unity.c -o st-$who-$side.o > report-$who-$side.txt 2>&1
    "$cc" "${common[@]}" "${extra[@]}" "${defines[@]}" -S -I"$in/sqlite" -I"$in" speedtest1-unity.c -o st-$who-$side.s > /dev/null 2>&1
  done
done
for pad in 0 16 32 48 64 80 96 112; do
  printf '.text\n.p2align 7\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' $pad > pad-$pad.s
  clang -c pad-$pad.s -o pad-$pad.o
  for who in base cand; do
    for side in vec novec; do
      clang -no-pie pad-$pad.o st-$who-$side.o -lm -ldl -o bin/st-$who-$side-$pad
    done
  done
done
sha256sum bin/* > images.sha256
