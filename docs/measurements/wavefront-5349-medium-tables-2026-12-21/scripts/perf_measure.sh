#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
IN="$ROOT/bench"
OUT="$ROOT/results"
CD=/dev/shm/5349-perf
rm -rf "$CD"; mkdir -p "$CD" "$OUT"
: > "$OUT/perf-stat-5349.tsv"
for round in $(seq 1 31); do
  for f in hello med16 med48; do
    if [ $((round % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
    for arm in $arms; do
      bin="$BL"; [ "$arm" = head ] && bin="$HL"
      csv="$CD/$f-$arm-$round.csv"
      perf stat -x, -e cycles,minor-faults,dTLB-load-misses -- taskset -c 2 "$bin" -w -c "$IN/$f.c" -o "$CD/out-$f-$arm.o" 2> "$csv"
      awk -F, -v f="$f" -v a="$arm" -v r="$round" '$3=="cycles"{c=$1} $3=="minor-faults"{m=$1} $3=="dTLB-load-misses"{d=$1} END{print f"\t"a"\t"r"\t"c"\t"m"\t"d}' "$csv" >> "$OUT/perf-stat-5349.tsv"
    done
  done
done
: > "$OUT/rss-5349.tsv"
for round in $(seq 1 15); do
  for f in hello med16 med48; do
    if [ $((round % 2)) -eq 1 ]; then arms="base head"; else arms="head base"; fi
    for arm in $arms; do
      bin="$BL"; [ "$arm" = head ] && bin="$HL"
      rss=$(/usr/bin/time -f '%M' taskset -c 2 "$bin" -w -c "$IN/$f.c" -o "$CD/out-$f-$arm.o" 2>&1 >/dev/null | tail -1)
      printf '%s\t%s\t%s\t%s\n' "$f" "$arm" "$round" "$rss" >> "$OUT/rss-5349.tsv"
    done
  done
done
rm -rf "$CD"
python3 - <<'PY'
from pathlib import Path
import statistics
root=Path('/home/david/buster-fast-bench/5349-deepseek/results')
rows=[l.split('\t') for l in (root/'perf-stat-5349.tsv').read_text().splitlines() if l]
for metric_idx,name in [(3,'cycles'),(4,'minor-faults'),(5,'dTLB-load-misses')]:
    print('==',name)
    for f in ['hello','med16','med48']:
        base=[int(r[metric_idx]) for r in rows if r[0]==f and r[1]=='base']
        head=[int(r[metric_idx]) for r in rows if r[0]==f and r[1]=='head']
        bm=statistics.median(base); hm=statistics.median(head)
        print(f'{f}: base_med={bm:.0f} head_med={hm:.0f} ratio={hm/bm:.4f} base_min={min(base)} head_min={min(head)}')
rssrows=[l.split('\t') for l in (root/'rss-5349.tsv').read_text().splitlines() if l]
print('== RSS KB')
for f in ['hello','med16','med48']:
    base=[int(r[3]) for r in rssrows if r[0]==f and r[1]=='base']
    head=[int(r[3]) for r in rssrows if r[0]==f and r[1]=='head']
    print(f'{f}: base_med={statistics.median(base):.0f} head_med={statistics.median(head):.0f} base_rng=({min(base)},{max(base)}) head_rng=({min(head)},{max(head)})')
PY
