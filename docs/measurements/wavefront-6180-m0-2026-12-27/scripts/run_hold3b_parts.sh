#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/6180-agy"
B="$ROOT/buster"
WFB="$B/build/wf_bench"
BIN="$ROOT/work/hold3_bins"
OUT="$ROOT/results"
SQ="$ROOT/wavefront-inputs/corpus/sqlite/sqlite3.c"

echo "=== HOLD 3B PRE-CHECK loadavg & ps ==="
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | head -n 6

# 1. M5 plain-compile gate (<= 1% gate on BOTH existing and new, --copies 8 --reps 15!)
echo "=== 1A. M5 PLAIN-COMPILE GATE (EXISTING, 8 copies x 15 reps) ==="
rm -rf /tmp/h3-m5-e /tmp/h3-m5-n
mkdir -p /tmp/h3-m5-e /tmp/h3-m5-n
"$WFB" --pair --cpu 2 --copies 8 --reps 15 --copy-dir /tmp/h3-m5-e --out-state existing --core-cycles -- \
  plain "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-m5-e/out0.o ::: \
  plain-again "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-m5-e/out1.o ::: \
  m5-eh "$BIN/cc-m5" -w -c "$SQ" -o /tmp/h3-m5-e/out2.o | tee "$OUT/h3_m5_existing.txt"

echo "=== 1B. M5 PLAIN-COMPILE GATE (NEW, 8 copies x 15 reps) ==="
"$WFB" --pair --cpu 2 --copies 8 --reps 15 --copy-dir /tmp/h3-m5-n --out-state new --core-cycles -- \
  plain "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-m5-n/out0.o ::: \
  plain-again "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-m5-n/out1.o ::: \
  m5-eh "$BIN/cc-m5" -w -c "$SQ" -o /tmp/h3-m5-n/out2.o | tee "$OUT/h3_m5_new.txt"
rm -rf /tmp/h3-m5-e /tmp/h3-m5-n

# 2. In-engine front-end / backend components: plain vs pos_nl vs mop_2a vs mop_2b vs rec_vars
echo "=== 2A. IN-ENGINE COMPONENTS (EXISTING, 6 copies x 15 reps) ==="
rm -rf /tmp/h3-comp
mkdir -p /tmp/h3-comp
"$WFB" --pair --cpu 2 --copies 6 --reps 15 --copy-dir /tmp/h3-comp --out-state existing --core-cycles -- \
  plain "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-comp/out0.o ::: \
  pos-nl "$BIN/cc-pos-nl" -w -c "$SQ" -o /tmp/h3-comp/out1.o ::: \
  mop-2a "$BIN/cc-mop-2a" -w -c "$SQ" -o /tmp/h3-comp/out2.o ::: \
  mop-2b "$BIN/cc-mop-2b" -w -c "$SQ" -o /tmp/h3-comp/out3.o ::: \
  rec-vars "$BIN/cc-rec-vars" -w -c "$SQ" -o /tmp/h3-comp/out4.o | tee "$OUT/h3_components.txt"
rm -rf /tmp/h3-comp

echo "=== 2B. ZEN 5 HARDWARE COUNTERS (CPU 2, perf stat -r 10, existing sqlite3.o) ==="
{
  "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-perf.o
  for arm in cc-plain cc-m5 cc-pos-nl cc-mop-2a cc-mop-2b cc-rec-vars; do
    echo "--- $arm ---"
    taskset -c 2 perf stat -r 10 -e cycles,instructions,branch-misses,L1-icache-load-misses,L1-dcache-load-misses,dTLB-load-misses,minor-faults \
      "$BIN/$arm" -w -c "$SQ" -o /tmp/h3-perf.o 2>&1 | grep -E "cycles|instructions|branch-misses|icache|dcache|dTLB|minor-faults|seconds time elapsed"
  done
  rm -f /tmp/h3-perf.o
} | tee "$OUT/h3_perf_counters.txt"

# 3. Extra Write & Output Strategy: existing MAP_SHARED vs new writev vs new allow_fresh MAP_SHARED
echo "=== 3A. EXTRA WRITE (EXISTING, 6 copies x 15 reps) ==="
rm -rf /tmp/h3-we /tmp/h3-wn
mkdir -p /tmp/h3-we /tmp/h3-wn
"$WFB" --pair --cpu 2 --copies 6 --reps 15 --copy-dir /tmp/h3-we --out-state existing --core-cycles -- \
  plain "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-we/out0.o ::: \
  alloc-1280 "$BIN/cc-w-alloc-1280" -w -c "$SQ" -o /tmp/h3-we/out1.o ::: \
  write-1280 "$BIN/cc-w-iovec-1280" -w -c "$SQ" -o /tmp/h3-we/out2.o ::: \
  alloc-1140 "$BIN/cc-w-alloc-1140" -w -c "$SQ" -o /tmp/h3-we/out3.o ::: \
  write-1140 "$BIN/cc-w-iovec-1140" -w -c "$SQ" -o /tmp/h3-we/out4.o | tee "$OUT/h3_write_existing.txt"

echo "=== 3B. EXTRA WRITE (NEW: direct writev vs allow_fresh MAP_SHARED, 5 copies x 15 reps) ==="
"$WFB" --pair --cpu 2 --copies 5 --reps 15 --copy-dir /tmp/h3-wn --out-state new --core-cycles -- \
  plain "$BIN/cc-plain" -w -c "$SQ" -o /tmp/h3-wn/out0.o ::: \
  alloc-1280 "$BIN/cc-w-alloc-1280" -w -c "$SQ" -o /tmp/h3-wn/out1.o ::: \
  writev-1280 "$BIN/cc-w-iovec-1280" -w -c "$SQ" -o /tmp/h3-wn/out2.o ::: \
  alloc-1140 "$BIN/cc-w-alloc-1140" -w -c "$SQ" -o /tmp/h3-wn/out3.o ::: \
  writev-1140 "$BIN/cc-w-iovec-1140" -w -c "$SQ" -o /tmp/h3-wn/out4.o ::: \
  freshmap-1140 "$BIN/cc-w-fresh-1140" -w -c "$SQ" -o /tmp/h3-wn/out5.o | tee "$OUT/h3_write_new.txt"
rm -rf /tmp/h3-we /tmp/h3-wn

echo "=== HOLD 3B POST-CHECK loadavg & ps ==="
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | head -n 6
echo "HOLD3B_DONE"
