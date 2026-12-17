#!/usr/bin/env bash
# The hybrid's bound: cand for segments whose stop is at least N bytes away, the engine's scanner for the rest.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
S="$DIR/skip"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra "$S/skipbench.c" -o "$S/skipbench"
cd "$S"
for c in sqlite shell raddbg radbin lnk lua musl; do
  echo "=== $c ==="
  "$S/skipbench" "$c.seg" 0 hyb512 | sed -n '1p;3p'
  "$S/skipbench" "$c.seg" 0 hyb2048 | sed -n '3p'
  for w in none ref cand hyb512 hyb2048; do
    line=$(taskset -c 2 perf stat -r 25 -x, -e cycles:u -e instructions:u -e branch-misses:u -- "$S/skipbench" "$c.seg" 0 "$w" 2>&1 >/dev/null | awk -F, '{printf "%s=%.4fM ", $3, $1/1e6}')
    echo "$w reps=0: $line"
  done
done
