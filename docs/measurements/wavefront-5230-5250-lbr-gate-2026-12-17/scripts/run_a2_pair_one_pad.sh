#!/usr/bin/env bash
set -euo pipefail
PAD="${1:-0}"
REPS="${2:-11}"
DIR="$HOME/buster-fast-bench/5230-5250-agy"
WB="$DIR/bin/wf_bench"
RES="$DIR/results"
CORP="/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
TMP="/dev/shm/wf_5230_pair_p${PAD}"
rm -rf "$TMP"
mkdir -p "$TMP/lua" "$TMP/musl"
trap 'rm -rf "$TMP"' EXIT

mapfile -t LUA_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/lua33.list"
mapfile -t MUSL_FILES < "$HOME/buster-fast-bench/wf-ceiling-agy/corpora/musl1336.list"

B="$DIR/base/buster-wf-cc-p${PAD}"
T="$DIR/toggle/buster-wf-cc-p${PAD}"
F="$DIR/forced/buster-wf-cc-p${PAD}"

OUT="$RES/partA_wf_bench_pair_p${PAD}.txt"
{
  echo "=== PRE-RUN LOAD (p${PAD}) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} > "$OUT"

run_suite() {
  local label="$1"
  local binA="$2"
  local flagA="$3"
  local binB="$4"
  local flagB="$5"
  local -a fa=() fb=()
  [[ -n "$flagA" ]] && fa=("$flagA")
  [[ -n "$flagB" ]] && fb=("$flagB")

  echo "" >> "$OUT"
  echo "================ $label (p${PAD}, reps=${REPS}) ================" >> "$OUT"

  "$WB" --cpu 2 --reps "$REPS" --bytes 9507037 --raw "$RES/raw_${label}_p${PAD}_sqlite3.raw" --pair -- \
    "A_sqlite3" "$binA" "${fa[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_a.o" ::: \
    "B_sqlite3" "$binB" "${fb[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "$CORP/sqlite/sqlite3.c" -o "$TMP/sq_b.o" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" --bytes 1182638 --raw "$RES/raw_${label}_p${PAD}_shell.raw" --pair -- \
    "A_shell" "$binA" "${fa[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh_a.o" ::: \
    "B_shell" "$binB" "${fb[@]}" -O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION -I"$CORP/sqlite" "$CORP/sqlite/shell.c" -o "$TMP/sh_b.o" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" --raw "$RES/raw_${label}_p${PAD}_raddbg.raw" --pair -- \
    "A_raddbg" "$binA" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad_a.o" ::: \
    "B_raddbg" "$binB" "${fb[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"raddbg\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/rad_b.o" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" --raw "$RES/raw_${label}_p${PAD}_radbin.raw" --pair -- \
    "A_radbin" "$binA" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radbin\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb_a.o" ::: \
    "B_radbin" "$binB" "${fb[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radbin\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/radbin/radbin_main.c" -o "$TMP/rb_b.o" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" --raw "$RES/raw_${label}_p${PAD}_lnk.raw" --pair -- \
    "A_lnk" "$binA" "${fa[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radlink\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c" -o "$TMP/lnk_a.o" ::: \
    "B_lnk" "$binB" "${fb[@]}" -O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL=\"radlink\" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system" "$RAD/src/linker/lnk.c" -o "$TMP/lnk_b.o" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" -C "$TMP/lua" --raw "$RES/raw_${label}_p${PAD}_lua33.raw" --pair -- \
    "A_lua33" "$binA" "${fa[@]}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" ::: \
    "B_lua33" "$binB" "${fb[@]}" -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c "${LUA_FILES[@]}" >> "$OUT" 2>&1

  "$WB" --cpu 2 --reps "$REPS" -C "$TMP/musl" --raw "$RES/raw_${label}_p${PAD}_musl1336.raw" --pair -- \
    "A_musl1336" "$binA" "${fa[@]}" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}" ::: \
    "B_musl1336" "$binB" "${fb[@]}" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 \
      -I"$CORP/libc/musl/arch/x86_64" -I"$CORP/libc/musl/arch/generic" -I"$CORP/musl-generated/obj/src/internal" \
      -I"$CORP/libc/musl/src/include" -I"$CORP/libc/musl/src/internal" -I"$CORP/musl-generated/obj/include" \
      -I"$CORP/libc/musl/include" -c "${MUSL_FILES[@]}" >> "$OUT" 2>&1
}

run_suite "base_vs_toggle_on" "$B" "" "$T" "--wf-stack-locals"
run_suite "base_vs_forced"    "$B" "" "$F" ""
if [[ "$PAD" == "0" ]]; then
  run_suite "toggle_off_vs_toggle_on" "$T" "" "$T" "--wf-stack-locals"
fi

{
  echo ""
  echo "=== POST-RUN LOAD (p${PAD}) ==="
  cat /proc/loadavg
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 8
} >> "$OUT"
echo "DONE pair p${PAD}"
