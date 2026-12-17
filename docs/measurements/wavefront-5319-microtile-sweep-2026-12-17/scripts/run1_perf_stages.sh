#!/usr/bin/env bash
set -euo pipefail
CORPUS_NAME="$1"
BASE="$HOME/buster-fast-bench/5319-agy"
REPO="$BASE/repo"
OUT="$BASE/out/perf_stages"
mkdir -p "$OUT"
source "$BASE/scripts/corp.sh"
WF="$REPO/build/buster-wf"

TMP="/dev/shm/wf5319_ps"
rm -rf "$TMP"
mkdir -p "$TMP"
trap 'rm -rf "$TMP"' EXIT

{
  log_load "perf_stages_${CORPUS_NAME}_start"
  if [ "$CORPUS_NAME" = "batches" ]; then
    for c in lua_lvm musl_vfprintf; do
      args_ps_for "$c"
      for T in "${TARGETS[@]}"; do
        echo ">>> CORPUS=$c TILE_TARGET=$T <<<"
        taskset -c 2 "$WF" --perf-stages 5 "$PS_SRC" "$TMP/out.o" --tile-target "$T" "${PS_FLAGS[@]}"
      done
    done
    for T in "${TARGETS[@]}"; do
      echo ">>> BATCH=lua TILE_TARGET=$T <<<"
      mkdir -p "$TMP/lua"
      taskset -c 2 "$WF" --bench-batch 5 --out-dir "$TMP/lua" --tile-target "$T" "${LUA_FLAGS[@]}" -- "${LUA_FILES[@]}"
    done
    for T in "${TARGETS[@]}"; do
      echo ">>> BATCH=musl TILE_TARGET=$T <<<"
      mkdir -p "$TMP/musl"
      taskset -c 2 "$WF" --bench-batch 3 --out-dir "$TMP/musl" --tile-target "$T" "${MUSL_INC[@]}" -- "${MUSL_FILES[@]}"
    done
  else
    args_ps_for "$CORPUS_NAME"
    for T in "${TARGETS[@]}"; do
      echo ">>> CORPUS=$CORPUS_NAME TILE_TARGET=$T <<<"
      taskset -c 2 "$WF" --perf-stages 5 "$PS_SRC" "$TMP/out.o" --tile-target "$T" "${PS_FLAGS[@]}"
    done
  fi
  log_load "perf_stages_${CORPUS_NAME}_end"
} > "$OUT/${CORPUS_NAME}.txt"
echo "Done perf-stages: $CORPUS_NAME ($(wc -l < "$OUT/${CORPUS_NAME}.txt") lines)"
