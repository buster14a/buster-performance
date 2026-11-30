#!/bin/bash
# #3479: speedtest1 and Lua 5.4.8 by Tier 1 at znver5 (#1189's flags), by main and the candidate, each linked by clang
# with a pad object first, 0 to 112 bytes past a 128-byte boundary: 8 placements.
# Usage: build-progs.sh MAIN_COMPILER CANDIDATE_COMPILER INPUTS OUT   (INPUTS: sqlite/, speedtest1.c, lua-5.4.8/)
set -euo pipefail
main=$1; cand=$2; in=$(cd "$3" && pwd); out=$4; mkdir -p "$out/bin"; cd "$out"
common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=znver5 -c)
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > speedtest1-unity.c
for side in main cand; do
  cc=$main; [ $side = cand ] && cc=$cand
  "$cc" "${common[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$in/sqlite" -I"$in" speedtest1-unity.c -o st-$side.o
  mkdir -p lua-$side
  for name in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
    "$cc" "${common[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$in/lua-5.4.8/src/$name.c" -o lua-$side/$name.o &
  done
  wait
done
for pad in 0 16 32 48 64 80 96 112; do
  printf '.text\n.p2align 7\n.fill %d,1,0x90\n.section .note.GNU-stack,"",@progbits\n' $pad > pad-$pad.s
  clang -c pad-$pad.s -o pad-$pad.o
  for side in main cand; do
    clang -no-pie pad-$pad.o st-$side.o -lm -ldl -o bin/st-$side-$pad
    clang -no-pie pad-$pad.o lua-$side/*.o -lm -ldl -o bin/lua-$side-$pad
  done
done
sha256sum bin/* > images.sha256
