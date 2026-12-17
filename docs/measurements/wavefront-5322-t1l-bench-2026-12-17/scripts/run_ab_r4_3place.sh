#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
AB="$DIR/ab_r4"
BIN="$AB/bin"
RES="$AB/results"
TMP="/dev/shm/wf_5322_abr4_$$"
WB="$DIR/bin/wf_bench"

mkdir -p "$BIN" "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 Round 4 3-placement finalists"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

VARIANTS=(stock v0_oob_fix s1_mini24_1w_pm s2_mini32_1w_pm)
PADS=(0 1040 2096)

RAD_COMMON=(-w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")

# 1. Bit-identity check (pad 0) on raddbg, radbin, lnk, sqlite3
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
  set -euo pipefail
  BIN="$1"; TMP="$2"; RAD="$3"; HDR="$4"; CORP="$5"
  FL_RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
  FL_SQ=(-c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
  "$BIN/cc_stock_p0" "${FL_RAD[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/b_dbg.o"
  "$BIN/cc_stock_p0" "${FL_RAD[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/b_bin.o"
  "$BIN/cc_stock_p0" "${FL_SQ[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/b_sq.o"
  for v in v0_oob_fix s1_mini24_1w_pm s2_mini32_1w_pm; do
    "$BIN/cc_${v}_p0" "${FL_RAD[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/${v}_dbg.o"
    "$BIN/cc_${v}_p0" "${FL_RAD[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/${v}_bin.o"
    "$BIN/cc_${v}_p0" "${FL_SQ[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/${v}_sq.o"
    cmp -s "$TMP/b_dbg.o" "$TMP/${v}_dbg.o" || { echo "DIFF raddbg $v"; exit 1; }
    cmp -s "$TMP/b_bin.o" "$TMP/${v}_bin.o" || { echo "DIFF radbin $v"; exit 1; }
    cmp -s "$TMP/b_sq.o" "$TMP/${v}_sq.o" || { echo "DIFF sqlite3 $v"; exit 1; }
    ok=0
    for try in 1 2; do
      "$BIN/cc_stock_p0" "${FL_RAD[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/b_lnk.o"
      "$BIN/cc_${v}_p0" "${FL_RAD[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/${v}_lnk.o"
      if cmp -s "$TMP/b_lnk.o" "$TMP/${v}_lnk.o"; then ok=1; break; fi
    done
    [ "$ok" = 1 ] || { echo "DIFF lnk $v"; exit 1; }
    echo "BIT_ID OK: $v"
  done
' _ "$BIN" "$TMP" "$RAD" "$HDR" "$CORP" | tee "$RES/bitid_r4.log"

# 2. --perf-stages 5 on raddbg for all 4 variants
for v in "${VARIANTS[@]}"; do
  echo "=== PS raddbg [$v] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    taskset -c 2 "$1" --perf-stages 5 "$2" "$3" "${@:4}"
  ' _ "$BIN/wf_$v" "$RAD/src/raddbg/raddbg_main.c" "$TMP/ps_${v}.o" "${RAD_COMMON[@]}" > "$RES/ps_raddbg_${v}.txt" 2>&1
  grep -E '^(uninstrumented_ref:|INTERN |FUNC_BODY |SUM_STAGES )' "$RES/ps_raddbg_${v}.txt"
done

# 3. 3-placement cold paired wf_bench (raddbg, radbin, lnk, sqlite3) x (pad 0, 1040, 2096)
for p in "${PADS[@]}"; do
  for corpus in raddbg radbin lnk sqlite3; do
    echo "=== PAIR [pad=$p $corpus] ==="
    env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
      set -euo pipefail
      WB="$1"; BIN="$2"; TMP="$3"; CORPUS="$4"; PAD="$5"; RAD="$6"; HDR="$7"; CORP="$8"
      FL_RAD=(-c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 "-DBUILD_GIT_HASH=\"5b0d5f6\"" -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I"$RAD/src" -I"$RAD/local" -I"$HDR/gui/freetype2" -I"$HDR/gui/libpng16" -isystem "$HDR/gui" -isystem "$HDR/clang" -isystem "$HDR/system")
      case "$CORPUS" in
        raddbg)  SRC="$RAD/src/raddbg/raddbg_main.c"; FL=("${FL_RAD[@]}") ;;
        radbin)  SRC="$RAD/src/radbin/radbin_main.c"; FL=("${FL_RAD[@]}") ;;
        lnk)     SRC="$RAD/src/linker/lnk.c";         FL=("${FL_RAD[@]}") ;;
        sqlite3) SRC="$CORP/sqlite/sqlite3.c";        FL=(-c -w -O0 -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
      esac
      "$WB" --cpu 2 --reps 9 --repeat 2 --pair -- \
        stock "$BIN/cc_stock_p${PAD}" "${FL[@]}" "$SRC" -o "$TMP/p_stock.o" ::: \
        v0_oob_fix "$BIN/cc_v0_oob_fix_p${PAD}" "${FL[@]}" "$SRC" -o "$TMP/p_v0.o" ::: \
        s1_mini24_1w_pm "$BIN/cc_s1_mini24_1w_pm_p${PAD}" "${FL[@]}" "$SRC" -o "$TMP/p_s1.o" ::: \
        s2_mini32_1w_pm "$BIN/cc_s2_mini32_1w_pm_p${PAD}" "${FL[@]}" "$SRC" -o "$TMP/p_s2.o"
    ' _ "$WB" "$BIN" "$TMP" "$corpus" "$p" "$RAD" "$HDR" "$CORP" > "$RES/pair_p${p}_${corpus}.txt" 2>&1
    grep -E "^(pair |  (stock|v0|s1|s2))" "$RES/pair_p${p}_${corpus}.txt"
  done
done

echo "=== ROUND 4 (3-PLACEMENT) COMPLETE ==="
