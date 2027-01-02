#!/usr/bin/env bash
set -euo pipefail

DIR="$HOME/buster-fast-bench/7272-neon"
BIN="$DIR/bin"
RES="$DIR/results"
PERFDIR="$DIR/perf"
SRC_SQLITE="/home/david/buster-fast-bench/7195-neon/inputs/corpus/sqlite/sqlite3.c"
mkdir -p "$RES" "$PERFDIR"

trap 'rm -f /dev/shm/wf7272_run_*' EXIT

# Capture host state before run
{
  echo "=== HOST BEFORE ==="
  date -Is
  uname -a
  cat /proc/cmdline
  echo "online=$(cat /sys/devices/system/cpu/online)"
  echo "smt_active=$(cat /sys/devices/system/cpu/smt/active)"
  echo "thp_enabled=$(cat /sys/kernel/mm/transparent_hugepage/enabled)"
  echo "thp_defrag=$(cat /sys/kernel/mm/transparent_hugepage/defrag)"
  echo "loadavg=$(cat /proc/loadavg)"
  grep -E '^(MemTotal|MemFree|MemAvailable|AnonHugePages):' /proc/meminfo
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} > "$RES/host_state.txt"

run_perf_stat_one() {
  local out_file="$1"
  shift
  local t0 t1 ext_ms
  t0=$(date +%s%N)
  perf stat -x, -e duration_time,cycles:u,cycles:k,instructions:u,instructions:k,page-faults -o "$out_file.perf" -- "$@" > "$out_file.stdout"
  t1=$(date +%s%N)
  ext_ms=$(awk -v a="$t0" -v b="$t1" 'BEGIN{printf "%.3f", (b-a)/1e6}')
  local dur_ms cu ck iu ik pf inner_ms
  dur_ms=$(awk -F, '$3=="duration_time"{printf "%.3f", $1/1e6}' "$out_file.perf")
  if [ -z "$dur_ms" ]; then dur_ms="$ext_ms"; fi
  cu=$(awk -F, '$3=="cycles:u"{print $1}' "$out_file.perf")
  ck=$(awk -F, '$3=="cycles:k"{print $1}' "$out_file.perf")
  iu=$(awk -F, '$3=="instructions:u"{print $1}' "$out_file.perf")
  ik=$(awk -F, '$3=="instructions:k"{print $1}' "$out_file.perf")
  pf=$(awk -F, '$3=="page-faults"{print $1}' "$out_file.perf")
  inner_ms=$(grep -oE 'wall_ms=[0-9.]+|wall_us=[0-9.]+' "$out_file.stdout" | head -n 1 | awk -F= '{if($1=="wall_us") printf "%.3f", $2/1000.0; else printf "%.3f", $2}')
  echo -e "${dur_ms}\t${inner_ms}\t${cu}\t${ck}\t${iu}\t${ik}\t${pf}"
}

read_vmstat_row() {
  awk '
    $1=="pgfault" {v["pgfault"]=$2}
    $1=="thp_fault_alloc" {v["thp_fault_alloc"]=$2}
    $1=="thp_fault_fallback" {v["thp_fault_fallback"]=$2}
    $1=="thp_split_pmd" {v["thp_split_pmd"]=$2}
    $1=="thp_deferred_split_page" {v["thp_deferred_split_page"]=$2}
    $1=="compact_stall" {v["compact_stall"]=$2}
    $1=="compact_fail" {v["compact_fail"]=$2}
    END {
      printf "%d %d %d %d %d %d %d\n",
        v["pgfault"], v["thp_fault_alloc"], v["thp_fault_fallback"],
        v["thp_split_pmd"], v["thp_deferred_split_page"], v["compact_stall"], v["compact_fail"]
    }
  ' /proc/vmstat
}

measure_vmstat_arm() {
  local suite="$1"
  local arm="$2"
  local reps="$3"
  shift 3
  local before after
  before=$(read_vmstat_row)
  for ((r=0; r<reps; r++)); do
    "$@" > /dev/null
  done
  after=$(read_vmstat_row)
  awk -v s="$suite" -v a="$arm" -v n="$reps" -v b="$before" -v e="$after" 'BEGIN{
    split(b, B, " "); split(e, E, " ");
    printf "%s\t%s\t%d", s, a, n;
    for (i=1; i<=7; i++) printf "\t%.2f", (E[i]-B[i])/n;
    printf "\n";
  }'
}

TMPF="/dev/shm/wf7272_run_tmp"
: > "$RES/perf_record.log"
T_START=$(date +%s)

# ==============================================================================
# EXPERIMENT A: 8-thread cold Wavefront sqlite3.c + 8-proc #5710/#5268 refs
# ==============================================================================
WF_ARMS=(worker-mmap preclone-packed preclone-1gib-2mib preclone-1gib-nohuge 8proc-thp 8proc-nohuge)
echo -e "round\tarm\touter_ms\tinner_ms\tcycles_u\tcycles_k\tinsns_u\tinsns_k\tpage_faults" > "$RES/wf_sqlite3_paired.tsv"

for arm in "${WF_ARMS[@]}"; do
  case "$arm" in
    8proc-thp)    taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p > /dev/null ;;
    8proc-nohuge) taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p --nohuge > /dev/null ;;
    *)            taskset -c 0-7 "$BIN/wf_vma_bench" --src "$SRC_SQLITE" --mode "$arm" --threads 8 --out-prefix /dev/shm/wf7272_run_w > /dev/null ;;
  esac
done

for ((round=1; round<=25; round++)); do
  n=${#WF_ARMS[@]}
  for ((k=0; k<n; k++)); do
    idx=$(( (k + round - 1) % n ))
    arm="${WF_ARMS[$idx]}"
    case "$arm" in
      8proc-thp)
        row=$(run_perf_stat_one "$TMPF" taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p) ;;
      8proc-nohuge)
        row=$(run_perf_stat_one "$TMPF" taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p --nohuge) ;;
      *)
        row=$(run_perf_stat_one "$TMPF" taskset -c 0-7 "$BIN/wf_vma_bench" --src "$SRC_SQLITE" --mode "$arm" --threads 8 --out-prefix /dev/shm/wf7272_run_w) ;;
    esac
    echo -e "${round}\t${arm}\t${row}" >> "$RES/wf_sqlite3_paired.tsv"
  done
done

echo -e "suite\tarm\treps\tpgfault\tthp_fault_alloc\tthp_fault_fallback\tthp_split_pmd\tthp_deferred_split_page\tcompact_stall\tcompact_fail" > "$RES/vmstat_deltas.tsv"
for arm in "${WF_ARMS[@]}"; do
  case "$arm" in
    8proc-thp)
      measure_vmstat_arm wf_sqlite3 "$arm" 5 taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p >> "$RES/vmstat_deltas.tsv" ;;
    8proc-nohuge)
      measure_vmstat_arm wf_sqlite3 "$arm" 5 taskset -c 0-7 "$BIN/wf_8proc_runner" --cc "$BIN/buster-cc" --src "$SRC_SQLITE" --procs 8 --out-prefix /dev/shm/wf7272_run_p --nohuge >> "$RES/vmstat_deltas.tsv" ;;
    *)
      measure_vmstat_arm wf_sqlite3 "$arm" 5 taskset -c 0-7 "$BIN/wf_vma_bench" --src "$SRC_SQLITE" --mode "$arm" --threads 8 --out-prefix /dev/shm/wf7272_run_w >> "$RES/vmstat_deltas.tsv" ;;
  esac
done

for arm in worker-mmap preclone-packed preclone-1gib-2mib preclone-1gib-nohuge 8proc-thp 8proc-nohuge; do
  case "$arm" in
    8proc-thp)
      perf record -e cycles:k -c 50003 -o "$PERFDIR/wf_${arm}.data" -- bash -c "for i in \$(seq 1 12); do taskset -c 0-7 '$BIN/wf_8proc_runner' --cc '$BIN/buster-cc' --src '$SRC_SQLITE' --procs 8 --out-prefix /dev/shm/wf7272_run_p >/dev/null; done" 2>> "$RES/perf_record.log" ;;
    8proc-nohuge)
      perf record -e cycles:k -c 50003 -o "$PERFDIR/wf_${arm}.data" -- bash -c "for i in \$(seq 1 12); do taskset -c 0-7 '$BIN/wf_8proc_runner' --cc '$BIN/buster-cc' --src '$SRC_SQLITE' --procs 8 --out-prefix /dev/shm/wf7272_run_p --nohuge >/dev/null; done" 2>> "$RES/perf_record.log" ;;
    *)
      perf record -e cycles:k -c 50003 -o "$PERFDIR/wf_${arm}.data" -- bash -c "for i in \$(seq 1 12); do taskset -c 0-7 '$BIN/wf_vma_bench' --src '$SRC_SQLITE' --mode '$arm' --threads 8 --out-prefix /dev/shm/wf7272_run_w >/dev/null; done" 2>> "$RES/perf_record.log" ;;
  esac
done

# ==============================================================================
# EXPERIMENT B: 8-lane cold arena.c / lane.c (4096 KiB and 512 KiB per worker)
# ==============================================================================
ARENA_ARMS=(arena-worker-nofix arena-worker-regions lane-scratch-worker worker-packed preclone-packed preclone-1gib-2mib preclone-1gib-nohuge)
echo -e "touch_kb\tround\tarm\touter_ms\tinner_ms\tcycles_u\tcycles_k\tinsns_u\tinsns_k\tpage_faults" > "$RES/arena_lane_paired.tsv"

for touch_kb in 4096 512; do
  for arm in "${ARENA_ARMS[@]}"; do
    taskset -c 0-7 "$BIN/arena_lane_vma_bench" --mode "$arm" --lanes 8 --touch-kb "$touch_kb" > /dev/null
  done
  for ((round=1; round<=31; round++)); do
    n=${#ARENA_ARMS[@]}
    for ((k=0; k<n; k++)); do
      idx=$(( (k + round - 1) % n ))
      arm="${ARENA_ARMS[$idx]}"
      row=$(run_perf_stat_one "$TMPF" taskset -c 0-7 "$BIN/arena_lane_vma_bench" --mode "$arm" --lanes 8 --touch-kb "$touch_kb")
      echo -e "${touch_kb}\t${round}\t${arm}\t${row}" >> "$RES/arena_lane_paired.tsv"
    done
  done
  for arm in "${ARENA_ARMS[@]}"; do
    measure_vmstat_arm "arena_${touch_kb}k" "$arm" 10 taskset -c 0-7 "$BIN/arena_lane_vma_bench" --mode "$arm" --lanes 8 --touch-kb "$touch_kb" >> "$RES/vmstat_deltas.tsv"
  done
done

for arm in arena-worker-nofix arena-worker-regions worker-packed preclone-packed preclone-1gib-2mib preclone-1gib-nohuge; do
  perf record -e cycles:k -c 25007 -o "$PERFDIR/arena4m_${arm}.data" -- bash -c "for i in \$(seq 1 30); do taskset -c 0-7 '$BIN/arena_lane_vma_bench' --mode '$arm' --lanes 8 --touch-kb 4096 >/dev/null; done" 2>> "$RES/perf_record.log"
done

for arm in arena-worker-regions lane-scratch-worker worker-packed preclone-1gib-2mib preclone-1gib-nohuge; do
  perf record -e cycles:k -c 10007 -o "$PERFDIR/arena512k_${arm}.data" -- bash -c "for i in \$(seq 1 40); do taskset -c 0-7 '$BIN/arena_lane_vma_bench' --mode '$arm' --lanes 8 --touch-kb 512 >/dev/null; done" 2>> "$RES/perf_record.log"
done

# Capture host state after run
{
  echo "=== HOST AFTER ==="
  date -Is
  echo "elapsed_s=$(( $(date +%s) - T_START ))"
  echo "loadavg=$(cat /proc/loadavg)"
  grep -E '^(MemTotal|MemFree|MemAvailable|AnonHugePages):' /proc/meminfo
  ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 12
} >> "$RES/host_state.txt"

rm -f /dev/shm/wf7272_run_*
echo "PAIRED BENCHMARK RUN COMPLETE in $(( $(date +%s) - T_START ))s"
