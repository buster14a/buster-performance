#!/usr/bin/env bash
set -euo pipefail

CASE="$1"
WORK=~/buster-fast-bench/census-5267-5283
HARNESS="$WORK/bin/memfd_parrun"
WORKER="$WORK/bin/memfd_worker"
RAW="$WORK/raw/part_b_memfd"
mkdir -p "$RAW"

OUT=/dev/shm/wf_partb_memfd_${CASE}_$$
rm -rf "$OUT"
mkdir -p "$OUT"
trap 'rm -rf "$OUT"' EXIT

# Exact Part A measured working sets (ZERO_KB=Class2 zero-init, SCRATCH_KB=Class1 overwrite-before-read, THP_KB=Part A AnonHugePages)
case "$CASE" in
  raddbg_1c)    N=1; CPU0=2; REPS=31; ZERO_KB=19484; SCRATCH_KB=22968; THP_KB=51200; REC_PERIOD=100003; REC_REPS=30 ;;
  sqlite_1c)    N=1; CPU0=2; REPS=31; ZERO_KB=4460;  SCRATCH_KB=4020;  THP_KB=12288; REC_PERIOD=100003; REC_REPS=80 ;;
  stdio_1c)     N=1; CPU0=2; REPS=51; ZERO_KB=896;   SCRATCH_KB=340;   THP_KB=2048;  REC_PERIOD=100003; REC_REPS=250 ;;
  musl_8c)      N=8; CPU0=0; REPS=31; ZERO_KB=5608;  SCRATCH_KB=924;   THP_KB=16384; REC_PERIOD=200003; REC_REPS=30 ;;
  lua_8c)       N=8; CPU0=0; REPS=31; ZERO_KB=4736;  SCRATCH_KB=1296;  THP_KB=14336; REC_PERIOD=200003; REC_REPS=30 ;;
  sqlite_8c)    N=8; CPU0=0; REPS=31; ZERO_KB=4460;  SCRATCH_KB=4020;  THP_KB=12288; REC_PERIOD=200003; REC_REPS=30 ;;
  *) echo "Unknown case: $CASE" >&2; exit 2 ;;
esac

LOG="$RAW/${CASE}.log"
{
  echo "=== PART B MEMFD CASE=$CASE (N=$N CPU0=$CPU0 ZERO=$ZERO_KB SCRATCH=$SCRATCH_KB THP=$THP_KB) START $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
  echo "loadavg_before: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
} > "$LOG"

MODES=(anon_thp_on anon_thp_off anon_thp_off_pop memfd_shared_zero_all memfd_shared_split memfd_shared_pop_split memfd_shared_unzero memfd_private_split)
SUMMARY="$RAW/${CASE}.summary.tsv"
printf "case\tmode\tn\tzero_kb\tscratch_kb\tthp_kb\treps\twall_med_ms\twall_min_ms\twall_max_ms\tcyc_u_M\tcyc_k_M\tminflt_per_rep\tclr_pct_k\tclr_M\tthrottle\twf_samples\n" > "$SUMMARY"

for mode in "${MODES[@]}"; do
  WALL_FILE="$RAW/${CASE}.${mode}.wall.txt"
  STAT_FILE="$RAW/${CASE}.${mode}.stat.csv"
  taskset -c 15 perf stat -x, -e cycles:u,cycles:k,minor-faults,major-faults -o "$STAT_FILE" -- "$HARNESS" "$REPS" "$CPU0" "$N" "$WORKER" "$mode" "$ZERO_KB" "$SCRATCH_KB" "$THP_KB" > "$WALL_FILE"
  awk -F, 'NF>=5 && $1 ~ /^[0-9]/ { if ($5 != "100.00") { printf("MUX_FAIL %s: %s\n", FILENAME, $0) > "/dev/stderr"; exit 1 } }' "$STAT_FILE"

  # Unthrottled perf record -e cycles:k on all key modes to measure exact clear_page_erms drop
  DATA="$OUT/rec_${mode}.data"
  taskset -c 15 perf record -q -e cycles:k -c "$REC_PERIOD" -o "$DATA" -- "$HARNESS" "$REC_REPS" "$CPU0" "$N" "$WORKER" "$mode" "$ZERO_KB" "$SCRATCH_KB" "$THP_KB" >/dev/null
  THR=$(perf report -D -i "$DATA" 2>/dev/null | grep -c 'PERF_RECORD_THROTTLE' || true)
  KPROF="$RAW/${CASE}.${mode}.kprof.txt"
  perf report -i "$DATA" --stdio --comm memfd_worker --percentage relative --no-children -n --percent-limit 0.2 > "$KPROF" 2>/dev/null
  WFS=$(perf script -i "$DATA" --comm memfd_worker 2>/dev/null | wc -l)
  CLR_PCT=$(awk '/clear_page/ {gsub("%","",$1); s+=$1} END {printf "%.2f", s+0}' "$KPROF")
  rm -f "$DATA"

  # Parse wall + stat (total runs in memfd_parrun = REPS + 1 because r=-1 is warmup)
  TOT_RUNS=$((REPS + 1))
  WMED=$(sed -n 's/.*wall_med_ms=\([0-9.]*\).*/\1/p' "$WALL_FILE")
  WMIN=$(sed -n 's/.*min=\([0-9.]*\).*/\1/p' "$WALL_FILE")
  WMAX=$(sed -n 's/.*max=\([0-9.]*\).*/\1/p' "$WALL_FILE")
  CYC_U=$(awk -F, -v r="$TOT_RUNS" '$3 ~ /cycles:u/ {printf "%.4f", $1/r/1e6}' "$STAT_FILE")
  CYC_K=$(awk -F, -v r="$TOT_RUNS" '$3 ~ /cycles:k/ {printf "%.4f", $1/r/1e6}' "$STAT_FILE")
  MFLT=$(awk -F, -v r="$TOT_RUNS" '$3 ~ /minor-faults/ {printf "%.0f", $1/r}' "$STAT_FILE")
  CLR_M=$(awk -v k="$CYC_K" -v p="$CLR_PCT" 'BEGIN {printf "%.4f", k * p / 100.0}')

  printf "%s\t%s\t%d\t%d\t%d\t%d\t%d\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\t%d\n" \
    "$CASE" "$mode" "$N" "$ZERO_KB" "$SCRATCH_KB" "$THP_KB" "$REPS" "$WMED" "$WMIN" "$WMAX" "$CYC_U" "$CYC_K" "$MFLT" "$CLR_PCT" "$CLR_M" "$THR" "$WFS" | tee -a "$SUMMARY"
done

{
  echo "loadavg_after: $(cat /proc/loadavg)"
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 10
  echo "=== PART B MEMFD CASE=$CASE DONE $(date -u +%Y-%m-%dT%H:%M:%SZ) ==="
} >> "$LOG"
