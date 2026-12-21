#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
IN="$ROOT/bench"
mkdir -p "$IN/out"
for f in hello med16 med48; do
  echo "== $f"
  for arm in base head; do
    bin="$BL"; [ "$arm" = head ] && bin="$HL"
    for r in 1 2 3; do
      perf stat -x, -e cycles,minor-faults,dTLB-load-misses -- "$bin" -w -c "$IN/$f.c" -o "$IN/out/$f-$arm-$r.o" 2> "$IN/out/perf-$f-$arm-$r.csv" || true
    done
  done
done
for f in hello med16 med48; do
  echo "== $f"
  for arm in base head; do
    for r in 1 2 3; do
      printf '%s %s ' "$f" "$arm"; grep -E 'cycles|minor-faults|dTLB-load-misses' "$IN/out/perf-$f-$arm-$r.csv" | awk -F, '{printf "%s=%s ", $3, $1}'; echo
    done
  done
done
