#!/usr/bin/env bash
# Builds #5521's Suite 1 programs (speedtest1, Lua 5.4.8 in link order 0 = alphabetical) with Wavefront -O0
# (buster-wf-cc) and clang -O2 -march=x86-64, the exact compile lines of tools/wavefront/wf_opt_bench.c.
# usage: build.sh BUSTER_WF_CC INPUTS OUT    (INPUTS = fetch-wavefront.sh layout plus speedtest1.c)
set -euo pipefail
WFCC=$1; IN=$2; OUT=$3
SQ="$IN/wf/corpus/sqlite"; LUA="$IN/wf/lua/src"
SQF=(-w -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$SQ")
LUAF=(-w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
UNITS="lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio"
for cfg in wf_O0 clang_O2; do
    d="$OUT/$cfg"; mkdir -p "$d/luaobj"
    if [ $cfg = wf_O0 ]; then CC=("$WFCC"); else CC=(clang -O2 -march=x86-64); fi
    "${CC[@]}" -c "${SQF[@]}" "$SQ/sqlite3.c" -o "$d/sqlite3.o" &
    "${CC[@]}" -c "${SQF[@]}" "$IN/speedtest1.c" -o "$d/speedtest1.o" &
    for u in $UNITS; do "${CC[@]}" -c "${LUAF[@]}" "$LUA/$u.c" -o "$d/luaobj/$u.o"; done
    wait
    clang -no-pie "$d/sqlite3.o" "$d/speedtest1.o" -o "$d/speedtest1" -lm -ldl
    objs=(); for u in $UNITS; do objs+=("$d/luaobj/$u.o"); done
    clang -no-pie "${objs[@]}" -lm -ldl -o "$d/lua"
    echo "$cfg built"
done
