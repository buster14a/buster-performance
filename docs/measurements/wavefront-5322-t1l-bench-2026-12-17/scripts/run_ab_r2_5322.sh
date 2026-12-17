#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/5322-agy"
CLANG="$(ls -d "$HOME"/.cache/buster/benchpress-clang/*/bin/clang | head -n 1)"
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
RAD="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/raddebugger"
HDR="$HOME/buster-fast-bench/wf-ceiling-agy/corpora/rad/headers"
AB="$DIR/ab_r2"
BIN="$AB/bin"
RES="$AB/results"
TMP="/dev/shm/wf_5322_abr2_$$"

mkdir -p "$BIN" "$RES" "$TMP"
trap 'rm -rf "$TMP"' EXIT

EXCL_ENV=(
  EXCLUSIVE_OWNER=agy-5322
  EXCLUSIVE_TITLE="Wavefront #5322 Phase C Round 2 branch-free A/B"
  EXCLUSIVE_LINK="https://github.com/buster14a/buster/issues/5322"
)

python3 "$DIR/gen_ab_r2_5322.py" "$DIR"

VARIANTS=(r1_l3reprobe r2_4w_m24_mkey r3_4w_m16_mkey r4_4w_m24_nomkey r5_2w_4w_m24 r6_1pass_nomru)

# 1. Build all 6 R2 variants
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 300 bash -c '
  set -euo pipefail
  CLANG="$1"; AB="$2"; BIN="$3"; shift 3
  for v in "$@"; do
    echo "[build $v]"
    "$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
      -I"$AB/$v/src" "$AB/$v/tools/wavefront/wf_driver.c" -o "$BIN/wf_$v" -lm
    "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror \
      -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start \
      -I"$AB/$v/src" "$AB/$v/tools/wavefront/wf_cc.c" -o "$BIN/cc_$v"
    nm -S "$BIN/cc_$v" | grep -E "wf_intern_batch_t1l|wf_intern_t1l_|wf_pp_intern_baked_zmm56" || true
  done
' _ "$CLANG" "$AB" "$BIN" "${VARIANTS[@]}" | tee "$RES/build_r2.log"

STOCK_CC="$DIR/bin/buster-wf-cc"
V0_CC="$DIR/ab/bin/cc_v0_oob_fix"
STOCK_WF="$DIR/bin/buster-wf"
V0_WF="$DIR/ab/bin/wf_v0_oob_fix"
WB="$DIR/bin/wf_bench"

RAD_DBG=(-O0 -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL='"raddbg"' -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")

# 2. Verify 100% .o bit-identity on raddbg, radbin, lnk, sqlite3 (with __TIME__ retry on lnk)
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; BIN="$2"; TMP="$3"; RAD="$4"; HDR="$5"; CORP="$6"; shift 6
  FL_DBG=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"raddbg\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
  FL_BIN=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radbin\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
  FL_LNK=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radlink\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
  FL_SQ=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION)
  "$STOCK" "${FL_DBG[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/b_dbg.o"
  "$STOCK" "${FL_BIN[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/b_bin.o"
  "$STOCK" "${FL_SQ[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/b_sq.o"
  for v in "$@"; do
    "$BIN/cc_$v" "${FL_DBG[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/${v}_dbg.o"
    "$BIN/cc_$v" "${FL_BIN[@]}" "$RAD/src/radbin/radbin_main.c" -o "$TMP/${v}_bin.o"
    "$BIN/cc_$v" "${FL_SQ[@]}" "$CORP/sqlite/sqlite3.c" -o "$TMP/${v}_sq.o"
    cmp -s "$TMP/b_dbg.o" "$TMP/${v}_dbg.o" || { echo "DIFF raddbg $v"; exit 1; }
    cmp -s "$TMP/b_bin.o" "$TMP/${v}_bin.o" || { echo "DIFF radbin $v"; exit 1; }
    cmp -s "$TMP/b_sq.o" "$TMP/${v}_sq.o" || { echo "DIFF sqlite3 $v"; exit 1; }
    ok=0
    for try in 1 2; do
      "$STOCK" "${FL_LNK[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/b_lnk.o"
      "$BIN/cc_$v" "${FL_LNK[@]}" "$RAD/src/linker/lnk.c" -o "$TMP/${v}_lnk.o"
      if cmp -s "$TMP/b_lnk.o" "$TMP/${v}_lnk.o"; then ok=1; break; fi
    done
    [ "$ok" = 1 ] || { echo "DIFF lnk $v"; exit 1; }
    echo "BIT_ID OK: $v (raddbg, radbin, lnk, sqlite3)"
  done
' _ "$STOCK_CC" "$BIN" "$TMP" "$RAD" "$HDR" "$CORP" "${VARIANTS[@]}" | tee "$RES/bitid_r2.log"

# 3. --perf-stages 5 on raddbg for v0_oob_fix + r1..r6 (1 lock each)
for v in "${VARIANTS[@]}"; do
  echo "=== PS raddbg [$v] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 120 bash -c '
    set -euo pipefail
    taskset -c 2 "$1" --perf-stages 5 "$2" "$3" "${@:4}"
  ' _ "$BIN/wf_$v" "$RAD/src/raddbg/raddbg_main.c" "$TMP/ps_${v}.o" "${RAD_DBG[@]}" > "$RES/ps_raddbg_${v}.txt" 2>&1
  grep -E '^(uninstrumented_ref:|INTERN |FUNC_BODY |SUM_STAGES )' "$RES/ps_raddbg_${v}.txt"
done

# 4. Cold paired wf_bench (raddbg, radbin, lnk, sqlite3): stock, v0_oob_fix, r1..r6 (8 arms!)
for corpus in raddbg radbin lnk sqlite3; do
  echo "=== COLD PAIR [$corpus] ==="
  env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
    set -euo pipefail
    WB="$1"; STOCK="$2"; V0="$3"; BIN="$4"; TMP="$5"; CORPUS="$6"; RAD="$7"; HDR="$8"; CORP="$9"
    shift 9
    case "$CORPUS" in
      raddbg)  SRC="$RAD/src/raddbg/raddbg_main.c"; FL=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"raddbg\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
      radbin)  SRC="$RAD/src/radbin/radbin_main.c"; FL=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radbin\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
      lnk)     SRC="$RAD/src/linker/lnk.c";         FL=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=1 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"radlink\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system") ;;
      sqlite3) SRC="$CORP/sqlite/sqlite3.c";        FL=(-O0 -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION) ;;
    esac
    CMD=("$WB" --cpu 2 --reps 9 --repeat 2 --pair -- stock "$STOCK" "${FL[@]}" "$SRC" -o "$TMP/p_stock.o" ::: v0_oob_fix "$V0" "${FL[@]}" "$SRC" -o "$TMP/p_v0.o")
    for v in "$@"; do
      CMD+=(::: "$v" "$BIN/cc_$v" "${FL[@]}" "$SRC" -o "$TMP/p_${v}.o")
    done
    "${CMD[@]}"
  ' _ "$WB" "$STOCK_CC" "$V0_CC" "$BIN" "$TMP" "$corpus" "$RAD" "$HDR" "$CORP" "${VARIANTS[@]}" > "$RES/pair_${corpus}.txt" 2>&1
  tail -n 20 "$RES/pair_${corpus}.txt"
done

# 5. perf stat cold raddbg for stock, v0_oob_fix, r1..r6
env "${EXCL_ENV[@]}" ~/buster-fast-bench/exclusive.sh timeout -k 5 180 bash -c '
  set -euo pipefail
  STOCK="$1"; V0="$2"; BIN="$3"; TMP="$4"; RAD="$5"; HDR="$6"; shift 6
  FL=(-O0 -c -D_GNU_SOURCE -DBUILD_CLI=0 -DBUILD_DEBUG=0 -DBUILD_GIT_HASH=0 -DBUILD_GIT_HASH_FULL=0 -DBUILD_TITLE_STRING_LITERAL="\"raddbg\"" -I"$RAD/src" -I"$HDR/clang" -I"$HDR/gui" -I"$HDR/system")
  for v in stock v0_oob_fix "$@"; do
    CC="$BIN/cc_$v"
    [ "$v" = "stock" ] && CC="$STOCK"
    [ "$v" = "v0_oob_fix" ] && CC="$V0"
    echo "--- perf stat cold raddbg [$v] ---"
    taskset -c 2 perf stat -r 5 -e cycles:u,instructions:u,branches:u,branch-misses:u,L1-dcache-load-misses:u -- \
      "$CC" "${FL[@]}" "$RAD/src/raddbg/raddbg_main.c" -o "$TMP/st_${v}.o" 2>&1 | grep -E "cycles:u|instructions:u|branches:u|branch-misses:u|L1-dcache-load-misses:u|seconds time"
  done
' _ "$STOCK_CC" "$V0_CC" "$BIN" "$TMP" "$RAD" "$HDR" "${VARIANTS[@]}" | tee "$RES/perf_stat_raddbg.txt"

echo "=== ROUND 2 A/B COMPLETE ==="
