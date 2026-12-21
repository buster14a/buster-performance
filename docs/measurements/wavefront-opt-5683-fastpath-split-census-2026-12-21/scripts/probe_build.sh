#!/usr/bin/env bash
# Cycles probe: Lua 5.4.8 at clang -O2 -march=x86-64 (wf_opt_bench's line), base and with lua-precall-split.patch,
# each linked in three orders (alphabetical, reverse, a fixed shuffle) as code-placement variants, plus a second
# copy of each base executable for the A/A control.
# usage: probe_build.sh LUA_SRC PATCH OUT
set -euo pipefail
SRC=$1; PATCH=$2; OUT=$3
UNITS=(lapi lauxlib lbaselib lcode lcorolib lctype ldblib ldebug ldo ldump lfunc lgc linit liolib llex lmathlib lmem loadlib lobject lopcodes loslib lparser lstate lstring lstrlib ltable ltablib ltm lua lundump lutf8lib lvm lzio)
SHUF=(lvm ltable lgc lapi lstring ldo lua lparser lcode llex lobject lfunc ltm lstate lauxlib lbaselib lstrlib ltablib lmathlib liolib loslib loadlib ldebug ldblib lcorolib lutf8lib linit lmem lzio lundump ldump lopcodes lctype)
mkdir -p "$OUT/src-split" "$OUT/obj-base" "$OUT/obj-split"
cp -a "$SRC/." "$OUT/src-split/"; (cd "$OUT/src-split" && patch -s -p1 < "$PATCH")
for u in "${UNITS[@]}"; do
    clang -O2 -march=x86-64 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$SRC/$u.c" -o "$OUT/obj-base/$u.o" &
    clang -O2 -march=x86-64 -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "$OUT/src-split/$u.c" -o "$OUT/obj-split/$u.o" &
    wait
done
for arm in base split; do
    for ord in 0 1 2; do
        case $ord in 0) list=("${UNITS[@]}");; 1) list=(); for ((i=${#UNITS[@]}-1;i>=0;i--)); do list+=("${UNITS[$i]}"); done;; 2) list=("${SHUF[@]}");; esac
        objs=(); for u in "${list[@]}"; do objs+=("$OUT/obj-$arm/$u.o"); done
        clang -no-pie "${objs[@]}" -lm -ldl -o "$OUT/lua-$arm-$ord"
    done
done
for ord in 0 1 2; do cp "$OUT/lua-base-$ord" "$OUT/lua-base2-$ord"; done
sha256sum "$OUT"/lua-*
