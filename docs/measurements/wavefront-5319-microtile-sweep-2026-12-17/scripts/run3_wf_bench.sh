#!/usr/bin/env bash
set -euo pipefail
MODE="$1"       # cold or warm
CORPUS_NAME="$2"
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
OUT="$BASE/out/wf_bench"
mkdir -p "$OUT/raw"
source "$BASE/scripts/corp.sh"
WFCC="$REPO/build/buster-wf-cc"
WF="$REPO/build/buster-wf"
WFB="$REPO/build/wf_bench"

TMP="/dev/shm/wf5319_wfb_${MODE}_${CORPUS_NAME}"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

{
  log_load "wf_bench_${MODE}_${CORPUS_NAME}_start"
  if [ "$MODE" = "cold" ]; then
    args_cc_for "$CORPUS_NAME" "$TMP"
    cd "$RUNDIR"
    "$WFB" --cpu 2 --reps 15 --repeat 2 --raw "$OUT/raw/cold_${CORPUS_NAME}.raw" --pair -- \
      T49152 "$WFCC" --tile-target 49152 "${ARGS[@]}" ::: \
      T24576 "$WFCC" --tile-target 24576 "${ARGS[@]}" ::: \
      T16384 "$WFCC" --tile-target 16384 "${ARGS[@]}" ::: \
      T8192  "$WFCC" --tile-target 8192  "${ARGS[@]}" ::: \
      T4096  "$WFCC" --tile-target 4096  "${ARGS[@]}" ::: \
      T2048  "$WFCC" --tile-target 2048  "${ARGS[@]}"
  else
    if [ "$CORPUS_NAME" = "lua" ]; then
      mkdir -p "$TMP/lua"
      "$WFB" --cpu 2 --reps 9 --repeat 2 --raw "$OUT/raw/warm_lua.raw" --pair -- \
        T49152 "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 49152 "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" ::: \
        T24576 "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 24576 "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" ::: \
        T16384 "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 16384 "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" ::: \
        T8192  "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 8192  "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" ::: \
        T4096  "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 4096  "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}" ::: \
        T2048  "$WF" --bench-batch 3 --out-dir "$TMP/lua" --tile-target 2048  "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}"
    elif [ "$CORPUS_NAME" = "musl" ]; then
      mkdir -p "$TMP/musl"
      "$WFB" --cpu 2 --reps 7 --repeat 2 --raw "$OUT/raw/warm_musl.raw" --pair -- \
        T49152 "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 49152 "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}" ::: \
        T24576 "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 24576 "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}" ::: \
        T16384 "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 16384 "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}" ::: \
        T8192  "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 8192  "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}" ::: \
        T4096  "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 4096  "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}" ::: \
        T2048  "$WF" --bench-batch 2 --out-dir "$TMP/musl" --tile-target 2048  "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}"
    else
      args_ps_for "$CORPUS_NAME"
      WREPS=5
      [ "$CORPUS_NAME" = "raddbg" ] && WREPS=3
      "$WFB" --cpu 2 --reps 9 --repeat 2 --raw "$OUT/raw/warm_${CORPUS_NAME}.raw" --pair -- \
        T49152 "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 49152 "${PS_FLAGS[@]}" ::: \
        T24576 "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 24576 "${PS_FLAGS[@]}" ::: \
        T16384 "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 16384 "${PS_FLAGS[@]}" ::: \
        T8192  "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 8192  "${PS_FLAGS[@]}" ::: \
        T4096  "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 4096  "${PS_FLAGS[@]}" ::: \
        T2048  "$WF" --bench-warm "$WREPS" "$PS_SRC" "$TMP/out.o" --tile-target 2048  "${PS_FLAGS[@]}"
    fi
  fi
  log_load "wf_bench_${MODE}_${CORPUS_NAME}_end"
} > "$OUT/${MODE}_${CORPUS_NAME}.txt"
echo "Done wf_bench: $MODE $CORPUS_NAME"
