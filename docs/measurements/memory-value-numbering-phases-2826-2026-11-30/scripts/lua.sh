#!/bin/bash
# usage: lua.sh COMPILER OUTDIR [extra args...] ; compiles Lua's 33 units into OUTDIR
C=$1; D=$2; shift 2
mkdir -p "$D"
L=/home/user/inputs/lua-5.4.8/src
for u in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
  "$C" --tier1 --lanes 1 -fno-asynchronous-unwind-tables "$@" -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$L/$u.c" -o "$D/$u.o" || echo "FAIL $u"
done
