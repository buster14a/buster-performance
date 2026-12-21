#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
B="$ROOT/bin/wf_bench"
IN="$ROOT/bench"
OUT="$ROOT/results"
CD=/dev/shm/5349-deepseek-copies
mkdir -p "$OUT" "$CD"
for f in hello med16 med48; do
  bytes=$(wc -c < "$IN/$f.c")
  echo "===== PAIR $f bytes=$bytes $(date -u +%T)"
  "$B" --cpu 2 --reps 31 --repeat 2 --sibling-max 2 --bytes "$bytes" -C "$ROOT" --copies 4 --copy-dir "$CD" --raw "$OUT/pair-$f.raw" --pair -- \
    base "$BL" -w -c "$IN/$f.c" -o "$CD/out-base-$f.o" ::: \
    head "$HL" -w -c "$IN/$f.c" -o "$CD/out-head-$f.o"
done
rm -rf "$CD"
