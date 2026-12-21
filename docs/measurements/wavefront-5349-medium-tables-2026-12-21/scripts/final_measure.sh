#!/bin/bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/5349-deepseek"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
cd "$ROOT/repo-head"
"$CLANG" -O3 -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -static -Wl,--wrap=__register_frame_info -Wl,--wrap=__deregister_frame_info -Wl,-e,wf_cc_start -Isrc tools/wavefront/wf_cc.c -o "$ROOT/bin/head/buster-wf-cc"
sha256sum "$ROOT/bin/base/buster-wf-cc" "$ROOT/bin/head/buster-wf-cc"
"$ROOT/pair_medium.sh" > "$ROOT/results/final-pair-medium.log" 2>&1
"$ROOT/full_corpora.sh" > "$ROOT/results/final-full-corpora.log" 2>&1
# perf stat and RSS interleaved on the final head binary
BL="$ROOT/bin/base/buster-wf-cc"
HL="$ROOT/bin/head/buster-wf-cc"
IN="$ROOT/bench"
OUT="$ROOT/results"
CD=/dev/shm/5349-final
rm -rf "$CD"; mkdir -p "$CD"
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
rows=[l.split('\t') for l in (root/'perf-stat-5349.tsv').read_text().splitlines() if l]
for idx,name in [(3,'cycles'),(4,'minor-faults'),(5,'dTLB-load-misses')]:
    print('==',name)
    for f in ['hello','med16','med48']:
        b=[int(r[idx]) for r in rows if r[0]==f and r[1]=='base']
        h=[int(r[idx]) for r in rows if r[0]==f and r[1]=='head']
        bm=statistics.median(b); hm=statistics.median(h)
        print(f'{f}: base={bm:.0f} head={hm:.0f} ratio={hm/bm:.4f} bmin={min(b)} hmin={min(h)}')
rssrows=[l.split('\t') for l in (root/'rss-5349.tsv').read_text().splitlines() if l]
print('== RSS KB')
for f in ['hello','med16','med48']:
    b=[int(r[3]) for r in rssrows if r[0]==f and r[1]=='base']
    h=[int(r[3]) for r in rssrows if r[0]==f and r[1]=='head']
    print(f'{f}: base={statistics.median(b):.0f} head={statistics.median(h):.0f} ratio={statistics.median(h)/statistics.median(b):.4f}')
PY
