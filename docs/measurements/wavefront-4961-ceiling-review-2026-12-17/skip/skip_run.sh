#!/usr/bin/env bash
# Builds the instrumented engine and skipbench with CI's clang, dumps segments for each corpus, verifies, and times.
set -euo pipefail
DIR=~/buster-fast-bench/5219-review-claude
CLANG=/home/david/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang
S="$DIR/skip"
OUT=/dev/shm/wf_skip_claude
rm -rf "$OUT"; mkdir -p "$OUT/lua" "$OUT/musl"
trap 'rm -rf "$OUT"' EXIT
if [ ! -x "$S/buster-wf-dump" ]; then
  "$CLANG" -O3 -march=znver5 -fno-strict-aliasing -DWF_SKIP_DUMP -I"$S/repo/src" "$S/repo/tools/wavefront/wf_driver.c" -o "$S/buster-wf-dump" -lm
fi
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra "$S/skipbench.c" -o "$S/skipbench"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -DSKIP_STATS "$S/skipbench.c" -o "$S/skipbench_stats"
source "$DIR/scripts/corp.sh"
for c in sqlite shell raddbg radbin lnk lua musl; do
  args_for "$c"
  cd "$RUNDIR"
  if [ ! -s "$S/$c.seg" ]; then WF_SKIP_DUMP="$S/$c.seg" "$S/buster-wf-dump" "${ARGS[@]}" >/dev/null 2>&1 || echo "dump failed for $c"; fi
done
cd "$S"
for c in sqlite shell raddbg radbin lnk lua musl; do
  echo "=== $c ==="
  "$S/skipbench_stats" "$c.seg" 0 new | head -2
  "$S/skipbench_stats" "$c.seg" 0 ref | head -1
  "$S/skipbench_stats" "$c.seg" 0 cand | sed -n "2p"
  for w in none ref new cand; do
    for reps in 0 100; do
      [ "$w" = none ] && [ "$reps" = 100 ] && continue
      line=$(taskset -c 2 perf stat -r 15 -x, -e cycles:u -e instructions:u -e branch-misses:u -- "$S/skipbench" "$c.seg" "$reps" "$w" 2>&1 >/dev/null | awk -F, '{printf "%s=%.4fM ", $3, $1/1e6}')
      echo "$w reps=$reps: $line"
    done
  done
done
