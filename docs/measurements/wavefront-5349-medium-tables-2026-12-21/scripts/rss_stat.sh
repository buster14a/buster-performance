#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
IN="$ROOT/bench"
OUT="$ROOT/results"
CD=/dev/shm/5349-rss
rm -rf "$CD"; mkdir -p "$CD" "$OUT"
: > "$OUT/rss-5349.tsv"
for round in $(seq 1 15); do
  for f in hello med16 med48; do
    if [ $((round % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
    for arm in $arms; do
      bin="$BL"; [ "$arm" = head ] && bin="$HL"
      rss=$("$ROOT/rss_helper" "$bin" -w -c "$IN/$f.c" -o "$CD/out-$f-$arm.o")
      printf '%s\t%s\t%s\t%s\n' "$f" "$arm" "$round" "$rss" >> "$OUT/rss-5349.tsv"
    done
  done
done
rm -rf "$CD"
python3 - <<'PY'
from pathlib import Path
import statistics
root=Path('/home/david/buster-fast-bench/5349-deepseek/results')
rows=[l.split('\t') for l in (root/'rss-5349.tsv').read_text().splitlines() if l]
print('== RSS KB')
for f in ['hello','med16','med48']:
    b=[int(r[3]) for r in rows if r[0]==f and r[1]=='base']
    h=[int(r[3]) for r in rows if r[0]==f and r[1]=='head']
    print(f'{f}: base_med={statistics.median(b):.0f} head_med={statistics.median(h):.0f} ratio={statistics.median(h)/statistics.median(b):.4f} base_rng=({min(b)},{max(b)}) head_rng=({min(h)},{max(h)})')
PY
# Build and run the stat-instrumented drivers at the same flags for exact vfs_slab.used.
F="-O3 -march=znver5 -fno-strict-aliasing -fno-stack-protector -w -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start"
cd "$ROOT/repo-base"
"$CLANG" $F -I src -I tools/wavefront "$ROOT/stat/wf_cc_stat_base.c" -o "$ROOT/stat/stat-base"
cd "$ROOT/repo-head"
"$CLANG" $F -I src -I tools/wavefront "$ROOT/stat/wf_cc_stat_head.c" -o "$ROOT/stat/stat-head"
for arm in base head; do
  echo "== STAT hello $arm"
  "$ROOT/stat/stat-$arm" -w -c "$IN/hello.c" -o "$ROOT/stat/hello-$arm.o" 2>&1 | grep -E "STAT_INIT|STAT_CAPS|STAT_END" | head -5
done
