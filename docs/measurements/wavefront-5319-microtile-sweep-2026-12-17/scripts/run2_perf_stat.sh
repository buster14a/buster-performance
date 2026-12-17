#!/usr/bin/env bash
set -euo pipefail
CORPUS_NAME="$1"
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
OUT="$BASE/out/perf_stat"
mkdir -p "$OUT"
source "$BASE/scripts/corp.sh"
WFCC="$REPO/build/buster-wf-cc"

TMP="/dev/shm/wf5319_stat_${CORPUS_NAME}"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

args_cc_for "$CORPUS_NAME" "$TMP"

# One untimed warmup to pre-create output .o files in /dev/shm so steady-state runs overwrite in place
# (matching wavefront-4961-ceiling-review-2026-12-17 and wf_bench --pair steady state).
(cd "$RUNDIR" && taskset -c 2 "$WFCC" --tile-target 49152 "${ARGS[@]}")

{
  log_load "perf_stat_${CORPUS_NAME}_start"
  for T in "${TARGETS[@]}"; do
    echo ">>> CORPUS=$CORPUS_NAME TILE_TARGET=$T PASS=A_CORE <<<"
    (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e cycles:u,cycles:k,instructions:u,minor-faults -- "$WFCC" --tile-target "$T" "${ARGS[@]}") 2>&1
    echo ">>> CORPUS=$CORPUS_NAME TILE_TARGET=$T PASS=B_DMND_MISS <<<"
    (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e L1-dcache-load-misses:u,l2_cache_req_stat.ls_rd_blk_c:u,ls_dmnd_fills_from_sys.local_ccx:u,ls_dmnd_fills_from_sys.dram_io_near:u -- "$WFCC" --tile-target "$T" "${ARGS[@]}") 2>&1
    echo ">>> CORPUS=$CORPUS_NAME TILE_TARGET=$T PASS=C_ALL_FILLS <<<"
    (cd "$RUNDIR" && taskset -c 2 perf stat -r 7 -e ls_dmnd_fills_from_sys.local_l2:u,ls_any_fills_from_sys.local_l2:u,ls_any_fills_from_sys.local_ccx:u,ls_any_fills_from_sys.dram_io_near:u -- "$WFCC" --tile-target "$T" "${ARGS[@]}") 2>&1
  done
  log_load "perf_stat_${CORPUS_NAME}_end"
} > "$OUT/${CORPUS_NAME}.txt"
echo "Done perf-stat: $CORPUS_NAME ($(wc -l < "$OUT/${CORPUS_NAME}.txt") lines)"
