#!/bin/bash
# buster#3776: the objects of speedtest1 (one unit, as measure-tier1-programs builds it) and Lua 5.4.8's 33 sources, by
# --tier1 --tier1-schedule=post -c at the AVX-512 targets, from one compiler. Usage: objects.sh COMPILER OUT SQLITE_DIR INPUTS_DIR
set -u
compiler=$1
out=$2
sqlite=$3
inputs=$4
mkdir -p "$out"
for march in znver5 x86-64-v4; do
    mkdir -p "$out/$march"
    "$compiler" --tier1 --tier1-schedule=post -fno-asynchronous-unwind-tables -march=$march -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE \
        -I"$sqlite" -I"$inputs" -c -o "$out/$march/speedtest1.o" "$inputs/speedtest1-unity.c" || echo "FAILED speedtest1 $march"
    for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
        "$compiler" --tier1 --tier1-schedule=post -fno-asynchronous-unwind-tables -march=$march -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c -o "$out/$march/$s.o" "$inputs/lua-5.4.8/src/$s.c" || echo "FAILED $s $march"
    done
done
