#!/usr/bin/env bash
set -euo pipefail
ROOT="$1"; CLANG="$2"; CORP="$3"; LUA_SRC="$4"; LUA_SCRIPTS="$5"; RAD_ROOT="$6"
OUT="/dev/shm/p5239_sz_$$"
trap "rm -rf $OUT" EXIT
mkdir -p "$OUT/base/lua" "$OUT/base/musl" "$OUT/head/lua" "$OUT/head/musl"

MUSL="$CORP/libc/musl"
MUSL_FLAGS=(-std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700
    "-I$MUSL/arch/x86_64" "-I$MUSL/arch/generic"
    "-I$CORP/musl-generated/obj/src/internal" "-I$MUSL/src/include" "-I$MUSL/src/internal"
    "-I$CORP/musl-generated/obj/include" "-I$MUSL/include")
declare -A seen_m=()
MUSL_FILES=()
for f in "$MUSL/src/"*/x86_64/*.c "$MUSL/src/"*/*.c; do
    bn=${f##*/}
    if [[ ! -v "seen_m[$bn]" ]]; then MUSL_FILES+=("$f"); seen_m[$bn]=1; fi
done
LUA_FLAGS=(-std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX)
LUA_FILES=()
for f in "$LUA_SRC/"*.c; do
    if [[ ${f##*/} != luac.c ]]; then LUA_FILES+=("$f"); fi
done
RAD_FLAGS=(-O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES
    -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\""
    -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103
    -nostdinc -I../src -I../local -I../../headers/gui/freetype2 -I../../headers/gui/libpng16
    -isystem ../../headers/gui -isystem ../../headers/clang -isystem ../../headers/system)

for arm in base head; do
    CC="$ROOT/bin/pads/buster-wf-cc-${arm}-p0"
    "$CC" -c -w "-I$CORP/sqlite" "$CORP/sqlite/sqlite3.c" -o "$OUT/$arm/sqlite3.o"
    "$CC" -c -w "-I$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$OUT/$arm/shell.o"
    (cd "$RAD_ROOT/build" && "$CC" -c -w "${RAD_FLAGS[@]}" ../src/radbin/radbin_main.c -o "$OUT/$arm/radbin.o")
    (cd "$RAD_ROOT/build" && "$CC" -c -w "${RAD_FLAGS[@]}" ../src/linker/lnk.c -o "$OUT/$arm/lnk.o")
    (cd "$RAD_ROOT/build" && "$CC" -c -w "${RAD_FLAGS[@]}" ../src/raddbg/raddbg_main.c -o "$OUT/$arm/raddbg.o")
    (cd "$OUT/$arm/lua" && "$CC" -c -w "${LUA_FLAGS[@]}" "${LUA_FILES[@]}")
    (cd "$OUT/$arm/musl" && "$CC" -c -w "${MUSL_FLAGS[@]}" "${MUSL_FILES[@]}")
done

python3 - "$OUT" << "PY" | tee "$ROOT/results/sizes/text_sizes_7corpora.txt"
import os, subprocess, sys, glob
out = sys.argv[1]
def text_size(paths):
    tot_t = 0
    tot_f = 0
    for p in paths:
        tot_f += os.path.getsize(p)
        r = subprocess.check_output(["readelf", "-SW", p], text=True)
        for line in r.splitlines():
            parts = line.split()
            if ".text" in parts:
                idx = parts.index(".text")
                if idx + 4 < len(parts):
                    tot_t += int(parts[idx + 4], 16)
                    break
    return tot_t, tot_f

corpora = [
    ("sqlite3", ["sqlite3.o"]),
    ("shell", ["shell.o"]),
    ("lua33", None),
    ("musl1336", None),
    ("radbin", ["radbin.o"]),
    ("lnk", ["lnk.o"]),
    ("raddbg", ["raddbg.o"]),
]
print(f"{'corpus':10s} {'base_text':>12s} {'head_text':>12s} {'delta_B':>11s} {'delta_%':>9s}   {'base_obj':>12s} {'head_obj':>12s} {'obj_%':>8s}")
sb = sh = ob = oh = 0
for name, rels in corpora:
    if name == "lua33":
        bp = sorted(glob.glob(f"{out}/base/lua/*.o"))
        hp = sorted(glob.glob(f"{out}/head/lua/*.o"))
    elif name == "musl1336":
        bp = sorted(glob.glob(f"{out}/base/musl/*.o"))
        hp = sorted(glob.glob(f"{out}/head/musl/*.o"))
    else:
        bp = [f"{out}/base/{r}" for r in rels]
        hp = [f"{out}/head/{r}" for r in rels]
    bt, bf = text_size(bp)
    ht, hf = text_size(hp)
    sb += bt; sh += ht; ob += bf; oh += hf
    dp = (ht - bt) * 100.0 / bt
    op = (hf - bf) * 100.0 / bf
    print(f"{name:10s} {bt:12d} {ht:12d} {ht-bt:+11d} {dp:+8.2f}%   {bf:12d} {hf:12d} {op:+7.2f}%")
print(f"{'TOTAL_7':10s} {sb:12d} {sh:12d} {sh-sb:+11d} {(sh-sb)*100.0/sb:+8.2f}%   {ob:12d} {oh:12d} {(oh-ob)*100.0/ob:+7.2f}%")
PY

for ldf in lld bfd; do
    "$CLANG" -no-pie -fuse-ld="$ldf" "$OUT/head/sqlite3.o" "$OUT/head/shell.o" -lpthread -ldl -lm -o "$OUT/sqlite3_$ldf"
    "$CLANG" -no-pie -fuse-ld="$ldf" "$OUT/head/lua/"*.o -lm -ldl -o "$OUT/lua_$ldf"
    echo "SELECT 1+2, hex(zeroblob(4)), typeof(3.14);" | "$OUT/sqlite3_$ldf" > "$OUT/sq_$ldf.out"
    for s in "$LUA_SCRIPTS/"*.lua; do
        "$OUT/lua_$ldf" "$s" >> "$OUT/lua_$ldf.out"
    done
done
cmp "$OUT/sq_lld.out" "$OUT/sq_bfd.out"
cmp "$OUT/lua_lld.out" "$OUT/lua_bfd.out"
echo "LD_LLD_AND_LD_BFD_PARITY_PASS" | tee -a "$ROOT/results/disasm/disasm_verify.txt"
