#!/usr/bin/env bash
set -euo pipefail
PAD="${1:-0}"
REPS="${2:-15}"
DIR="$HOME/buster-fast-bench/census-5276-5245-5278-funcbody"
WB="$DIR/bin/wf_bench"
OUT_DIR="$DIR/out/b1_pair_v2"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
STAGED="$HOME/buster-fast-bench/census-5254-5282-5289/corpora"
RAD="$STAGED/rad/raddebugger"
HDR="$STAGED/rad/headers"
mapfile -t LUA_FILES < "$STAGED/lua33.list"
mapfile -t MUSL_FILES < "$STAGED/musl1336.list"
RADF=(-O0 -c -D_GNU_SOURCE -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -I"$HDR/system")

TMP="/dev/shm/wf_b1_pair_v2_p${PAD}"
rm -rf "$TMP"
mkdir -p "$TMP/lua" "$TMP/musl" "$OUT_DIR"
trap 'rm -rf "$TMP"' EXIT

A="$DIR/bin/buster-wf-cc-stock-p${PAD}"
B="$DIR/bin/buster-wf-cc-cmov-v2-p${PAD}"
OUT="$OUT_DIR/pair_v2_p${PAD}.txt"

{
  echo "=== PRE-RUN LOAD (v2 p${PAD}, reps=${REPS}) $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk 'NR<=8'
} > "$OUT"

echo "=== sqlite3 (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" --bytes 9507037 --raw "$OUT_DIR/raw_v2_p${PAD}_sqlite3.raw" --pair -- \
  "stock_sqlite3"  "$A" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_a.o" ::: \
  "cmovv2_sqlite3" "$B" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_b.o" >> "$OUT" 2>&1

echo "=== shell (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" --bytes 1182638 --raw "$OUT_DIR/raw_v2_p${PAD}_shell.raw" --pair -- \
  "stock_shell"  "$A" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh_a.o" ::: \
  "cmovv2_shell" "$B" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh_b.o" >> "$OUT" 2>&1

echo "=== raddbg (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" --raw "$OUT_DIR/raw_v2_p${PAD}_raddbg.raw" --pair -- \
  "stock_raddbg"  "$A" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad_a.o" ::: \
  "cmovv2_raddbg" "$B" "${RADF[@]}" -DBUILD_CLI=0 "-DBUILD_TITLE_STRING_LITERAL=\"raddbg\"" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad_b.o" >> "$OUT" 2>&1

echo "=== radbin (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" --raw "$OUT_DIR/raw_v2_p${PAD}_radbin.raw" --pair -- \
  "stock_radbin"  "$A" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb_a.o" ::: \
  "cmovv2_radbin" "$B" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radbin\"" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb_b.o" >> "$OUT" 2>&1

echo "=== lnk (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" --raw "$OUT_DIR/raw_v2_p${PAD}_lnk.raw" --pair -- \
  "stock_lnk"  "$A" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"" "$RAD/src/linker/lnk.c" -o "$TMP/lnk_a.o" ::: \
  "cmovv2_lnk" "$B" "${RADF[@]}" -DBUILD_CLI=1 "-DBUILD_TITLE_STRING_LITERAL=\"radlink\"" "$RAD/src/linker/lnk.c" -o "$TMP/lnk_b.o" >> "$OUT" 2>&1

echo "=== lua (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" -C "$TMP/lua" --raw "$OUT_DIR/raw_v2_p${PAD}_lua.raw" --pair -- \
  "stock_lua"  "$A" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" ::: \
  "cmovv2_lua" "$B" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" >> "$OUT" 2>&1

echo "=== musl (v2 p${PAD}) ===" >> "$OUT"
"$WB" --cpu 2 --reps "$REPS" -C "$TMP/musl" --raw "$OUT_DIR/raw_v2_p${PAD}_musl.raw" --pair -- \
  "stock_musl"  "$A" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
    -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}" ::: \
  "cmovv2_musl" "$B" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
    -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
    -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
    -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}" >> "$OUT" 2>&1

{
  echo ""
  echo "=== POST-RUN LOAD (v2 p${PAD}) $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | awk 'NR<=8'
} >> "$OUT"
echo "DONE pair v2 p${PAD}"
