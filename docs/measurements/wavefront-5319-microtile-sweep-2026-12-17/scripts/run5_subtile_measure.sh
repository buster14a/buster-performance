#!/usr/bin/env bash
set -euo pipefail
STEP="$1"
CORPUS_NAME="${2:-all}"
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
SUB="$BASE/subtile_probe"
OUT="$BASE/out/subtile_probe"
mkdir -p "$OUT/raw"
source "$BASE/scripts/corp.sh"
WFB="$REPO/build/wf_bench"
SUBS=(49152 16384 8192 4096 2048)

TMP="/dev/shm/wf5319_sub_${STEP}_${CORPUS_NAME}"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

if [ "$STEP" = "nm_sha" ]; then
  {
    echo "=== nm -nS comparison (sub49152 vs sub2048) ==="
    for S in "${SUBS[@]}"; do
      echo "--- buster-wf-cc-sub${S} ---"
      nm -nS "$SUB/bin/buster-wf-cc-sub${S}" | grep -E ' wf_(lex_tile_core|intern_tile|pp_expand_raw_to_tile|structure_tile|lower_tile|compile_memory)\b'
    done
    echo "=== SHA-256 bit-identity across SUBTILE_CAP ==="
    for c in sqlite raddbg radbin lnk lua musl; do
      for S in "${SUBS[@]}"; do
        args_cc_for "$c" "$TMP/$c/S$S"
        (cd "$RUNDIR" && "$SUB/bin/buster-wf-cc-sub${S}" "${ARGS[@]}")
        (cd "$RUNDIR" && find . -maxdepth 1 -name '*.o' -print0 | LC_ALL=C sort -z | xargs -0 sha256sum) > "$TMP/$c/S${S}.sha256"
      done
      ok=1
      for S in 16384 8192 4096 2048; do
        diff -q "$TMP/$c/S49152.sha256" "$TMP/$c/S${S}.sha256" >/dev/null || ok=0
      done
      echo "  $c: subtile_bit_identical=$ok"
    done
  } > "$OUT/nm_sha.txt"
  cat "$OUT/nm_sha.txt"
elif [ "$STEP" = "perf_stages" ]; then
  args_ps_for "$CORPUS_NAME"
  {
    log_load "sub_ps_${CORPUS_NAME}_start"
    for S in "${SUBS[@]}"; do
      echo ">>> CORPUS=$CORPUS_NAME SUBTILE=$S <<<"
      taskset -c 2 "$SUB/bin/buster-wf-sub${S}" --perf-stages 5 "$PS_SRC" "$TMP/out.o" "${PS_FLAGS[@]}"
    done
    log_load "sub_ps_${CORPUS_NAME}_end"
  } > "$OUT/ps_${CORPUS_NAME}.txt"
  echo "Done subtile perf-stages: $CORPUS_NAME"
elif [ "$STEP" = "cold_pair" ]; then
  args_cc_for "$CORPUS_NAME" "$TMP"
  {
    log_load "sub_cold_${CORPUS_NAME}_start"
    cd "$RUNDIR"
    "$WFB" --cpu 2 --reps 15 --repeat 2 --raw "$OUT/raw/cold_${CORPUS_NAME}.raw" --pair -- \
      S49152 "$SUB/bin/buster-wf-cc-sub49152" "${ARGS[@]}" ::: \
      S16384 "$SUB/bin/buster-wf-cc-sub16384" "${ARGS[@]}" ::: \
      S8192  "$SUB/bin/buster-wf-cc-sub8192"  "${ARGS[@]}" ::: \
      S4096  "$SUB/bin/buster-wf-cc-sub4096"  "${ARGS[@]}" ::: \
      S2048  "$SUB/bin/buster-wf-cc-sub2048"  "${ARGS[@]}"
    log_load "sub_cold_${CORPUS_NAME}_end"
  } > "$OUT/cold_${CORPUS_NAME}.txt"
  echo "Done subtile cold_pair: $CORPUS_NAME"
elif [ "$STEP" = "perf_stat" ]; then
  args_cc_for "$CORPUS_NAME" "$TMP"
  (cd "$RUNDIR" && taskset -c 2 "$SUB/bin/buster-wf-cc-sub49152" "${ARGS[@]}")
  {
    log_load "sub_stat_${CORPUS_NAME}_start"
    # Warm pass first (not recorded) so T/S ordering has zero post-settle first-run bias!
    (cd "$RUNDIR" && taskset -c 2 "$SUB/bin/buster-wf-cc-sub49152" "${ARGS[@]}") >/dev/null 2>&1
    for S in 49152 16384 8192 4096 2048; do
      echo ">>> CORPUS=$CORPUS_NAME SUBTILE=$S PASS=A_CORE <<<"
      (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e cycles:u,cycles:k,instructions:u,minor-faults -- "$SUB/bin/buster-wf-cc-sub${S}" "${ARGS[@]}") 2>&1
      echo ">>> CORPUS=$CORPUS_NAME SUBTILE=$S PASS=B_DMND_MISS <<<"
      (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e L1-dcache-load-misses:u,l2_cache_req_stat.ls_rd_blk_c:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_near:u -- "$SUB/bin/buster-wf-cc-sub${S}" "${ARGS[@]}") 2>&1
    done
    # Also reverse-order check of stock --tile-target (2048 -> 49152) on raddbg/sqlite
    WFCC="$REPO/build/buster-wf-cc"
    for T in 2048 4096 8192 16384 24576 49152; do
      echo ">>> STOCK_REV CORPUS=$CORPUS_NAME TILE_TARGET=$T PASS=A_CORE <<<"
      (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e cycles:u,cycles:k,instructions:u,minor-faults -- "$WFCC" --tile-target "$T" "${ARGS[@]}") 2>&1
    done
    log_load "sub_stat_${CORPUS_NAME}_end"
  } > "$OUT/stat_${CORPUS_NAME}.txt"
  echo "Done subtile perf_stat: $CORPUS_NAME"
fi
