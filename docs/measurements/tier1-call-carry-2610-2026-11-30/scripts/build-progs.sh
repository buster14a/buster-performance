#!/bin/bash
# build-progs.sh COMPILER OUTDIR [lua]: tagged Tier 1 builds of speedtest1 (and Lua) at baseline x86-64, linked by clang.
set -euo pipefail
cc=$1; out=$2; which=${3:-st}
in=/root/inputs
mkdir -p "$out"
common=(--tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c)
if [[ $which == st || $which == both ]]; then
  printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > "$in/speedtest1-unity.c"
  rm -f "$out/speedtest1.tags"
  BUSTER_TIER1_KINDS="$out/speedtest1.tags" "$cc" "${common[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$in/sqlite" -I"$in" "$in/speedtest1-unity.c" -o "$out/speedtest1.o" 2> "$out/speedtest1.log"
  clang -no-pie "$out/speedtest1.o" -lm -ldl -o "$out/speedtest1"
  objdump -d --no-show-raw-insn "$out/speedtest1" > "$out/speedtest1.dis"
fi
if [[ $which == lua || $which == both ]]; then
  rm -f "$out/lua.tags"; mkdir -p "$out/luao"
  for name in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
    BUSTER_TIER1_KINDS="$out/lua.tags" "$cc" "${common[@]}" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$in/lua-5.4.8/src/$name.c" -o "$out/luao/$name.o" 2>> "$out/lua.log" &
  done
  wait
  clang -no-pie "$out"/luao/*.o -lm -ldl -o "$out/lua"
  objdump -d --no-show-raw-insn "$out/lua" > "$out/lua.dis"
fi
