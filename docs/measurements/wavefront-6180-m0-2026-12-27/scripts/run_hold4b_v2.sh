#!/usr/bin/env bash
set -euo pipefail
ROOT="$HOME/buster-fast-bench/6180-agy"
B="$ROOT/buster"
WFB="$B/build/wf_bench"
BIN3="$ROOT/work/hold3_bins"
BIN4="$ROOT/work/hold4_bins"
OUT="$ROOT/results"
SQ="$ROOT/wavefront-inputs/corpus/sqlite/sqlite3.c"
mkdir -p "$OUT"

echo "=== HOLD 4B v2 PRE-CHECK loadavg & ps (after 1s settle) ==="
sleep 1
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | awk 'NR<=6'

run_pair() {
  local tag="$1" state="$2" b1="$3" f1="$4" l2="$5" b2="$6" f2="$7"
  rm -rf /tmp/h4p && mkdir -p /tmp/h4p
  echo "=== PAIR: $tag ($state, 8 copies x 15 reps) ==="
  "$WFB" --pair --cpu 2 --copies 8 --reps 15 --copy-dir /tmp/h4p --out-state "$state" --core-cycles -- \
    plain "$b1" $f1 -w -c "$SQ" -o /tmp/h4p/out0.o ::: \
    "$l2" "$b2" $f2 -w -c "$SQ" -o /tmp/h4p/out1.o > "$OUT/h4_${tag}.txt"
  grep -E "^(copies|copies-cycles|control|  plain|  ${l2})" "$OUT/h4_${tag}.txt" | tail -n 12
  rm -rf /tmp/h4p
}

# 1. EXISTING OBJECT: symmetric 2-arm pairs (zero ring-order bias!)
run_pair aa_existing   existing "$BIN4/cc-e2e"   ""   plain-again "$BIN4/cc-e2e"      ""
run_pair ord_existing  existing "$BIN3/cc-plain" ""   e2e-plain   "$BIN4/cc-e2e"      ""
run_pair live_existing existing "$BIN4/cc-e2e"   ""   dbg-live    "$BIN4/cc-e2e"      "-g"
run_pair 161k_existing existing "$BIN4/cc-e2e"   ""   dbg-161k    "$BIN4/cc-e2e-161k" "-g"
run_pair fold_existing existing "$BIN4/cc-e2e"   ""   dbg-fold    "$BIN4/cc-e2e-fold" "-g"

# 2. NEW OBJECT: symmetric 2-arm pairs
run_pair aa_new        new      "$BIN4/cc-e2e"   ""   plain-again "$BIN4/cc-e2e"      ""
run_pair live_new      new      "$BIN4/cc-e2e"   ""   dbg-live    "$BIN4/cc-e2e"      "-g"
run_pair 161k_new      new      "$BIN4/cc-e2e"   ""   dbg-161k    "$BIN4/cc-e2e-161k" "-g"
run_pair fold_new      new      "$BIN4/cc-e2e"   ""   dbg-fold    "$BIN4/cc-e2e-fold" "-g"

# 3. UN-MULTIPLEXED ZEN 5 HARDWARE COUNTERS (two <=4-PMC groups -> 100% running, ZERO multiplexing!)
echo "=== UN-MULTIPLEXED ZEN 5 HARDWARE COUNTERS (CPU 2, perf stat -r 10, existing) ==="
{
  "$BIN4/cc-e2e" -w -c "$SQ" -o /tmp/h4-p0.o
  "$BIN4/cc-e2e" -g -w -c "$SQ" -o /tmp/h4-p1.o
  "$BIN4/cc-e2e-161k" -g -w -c "$SQ" -o /tmp/h4-p2.o
  "$BIN4/cc-e2e-fold" -g -w -c "$SQ" -o /tmp/h4-p3.o
  for entry in \
    "plain|$BIN4/cc-e2e||/tmp/h4-p0.o" \
    "dbg-live|$BIN4/cc-e2e|-g|/tmp/h4-p1.o" \
    "dbg-161k|$BIN4/cc-e2e-161k|-g|/tmp/h4-p2.o" \
    "dbg-fold|$BIN4/cc-e2e-fold|-g|/tmp/h4-p3.o"; do
    IFS='|' read -r nm bin flg outo <<< "$entry"
    echo "--- EXISTING: $nm (group1: core/insns/bmiss) ---"
    taskset -c 2 perf stat -r 10 -e cycles,cycles:u,cycles:k,instructions,branch-misses \
      "$bin" $flg -w -c "$SQ" -o "$outo" 2>&1 | grep -E "cycles|instructions|branch-misses|seconds time elapsed"
    echo "--- EXISTING: $nm (group2: L1I/L1D/dTLB/faults) ---"
    taskset -c 2 perf stat -r 10 -e L1-icache-load-misses,L1-dcache-load-misses,dTLB-load-misses,minor-faults \
      "$bin" $flg -w -c "$SQ" -o "$outo" 2>&1 | grep -E "icache|dcache|dTLB|minor-faults|seconds time elapsed"
  done
  rm -f /tmp/h4-p0.o /tmp/h4-p1.o /tmp/h4-p2.o /tmp/h4-p3.o
} | tee "$OUT/h4_e2e_perf.txt"

echo "=== HOLD 4B v2 POST-CHECK loadavg & ps ==="
cat /proc/loadavg
ps -eo pid,comm,pcpu,psr --sort=-pcpu | awk 'NR<=6'
echo "HOLD4B_V2_DONE"
