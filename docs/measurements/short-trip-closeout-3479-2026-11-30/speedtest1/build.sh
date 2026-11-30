#!/bin/bash
# #3479's close-out: speedtest1 by one Tier 1 compiler at znver5 (#1189's flags), with the loop vectorizer (vec, the
# default) and without it (novec, --tier1-passes=-vectorize), each linked by clang after a pad object 0 to 112 bytes
# past a 128-byte boundary: 8 placements. Usage: build.sh COMPILER INPUTS OUT   (INPUTS: sqlite/, speedtest1.c)
set -euo pipefail
cc=$1; in=$(cd "$2" && pwd); out=$3; mkdir -p "$out/bin"; cd "$out"
common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=znver5 -c --tier1-report)
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > speedtest1-unity.c
for side in vec novec; do
  extra=(); [ $side = novec ] && extra=(--tier1-passes=-vectorize)
  "$cc" "${common[@]}" "${extra[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$in/sqlite" -I"$in" speedtest1-unity.c -o st-$side.o > report-$side.txt 2>&1
done
for pad in 0 16 32 48 64 80 96 112; do
  printf '.text\n.p2align 7\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' $pad > pad-$pad.s
  clang -c pad-$pad.s -o pad-$pad.o
  for side in vec novec; do
    clang -no-pie pad-$pad.o st-$side.o -lm -ldl -o bin/st-$side-$pad
  done
done
sha256sum bin/* > images.sha256
