#!/usr/bin/env bash
# Warm and touched-memory steps of one corpus, run under the lock by queue3.sh (buster#5673).
# usage: warm.sh CORPUS STEP
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1; STEP=$2
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"; args_for "$C"
RES=$W/res/$C; mkdir -p "$RES"
CC=$W/bin/buster-wf-cc; WF=$W/bin/buster-wf
cd "$RUNDIR"
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults,major-faults,context-switches,cpu-migrations
# buster-wf --bench-warm REPS IN OUT FLAGS: the unit's flags without -c, the input and -o.
warm_args() {
  WARGS=(); IN=""
  local skip=0 a
  for a in "${ARGS[@]}"; do
    if [ "$skip" = 1 ]; then skip=0; continue; fi
    case "$a" in -c) ;; -o) skip=1 ;; *.c) IN=$a ;; *) WARGS+=("$a") ;; esac
  done
}
case "$STEP" in
smaps_thpoff)   # what the compile touches, in 4 KiB pages
  "$CC" "${ARGS[@]}" || exit 1
  strace -f -o /dev/null -e trace=exit_group -e inject=exit_group:delay_enter=2000000 "$W/bin/thpoff" "$CC" "${ARGS[@]}" &
  sleep 1
  pid=$(pgrep -x buster-wf-cc | head -1)
  cat "/proc/$pid/smaps" > "$RES/smaps_thpoff.txt"; grep -E '^(VmPeak|VmSize|VmRSS|VmHWM|RssAnon|RssFile|RssShmem|VmPTE)' "/proc/$pid/status" > "$RES/status_thpoff.txt"
  wait
  ;;
stat_thpoff)
  "$CC" "${ARGS[@]}" || exit 1
  taskset -c 2 perf stat -x, -r 15 -e "$EV" -o "$RES/stat_thpoff.csv" -- "$W/bin/thpoff" "$CC" "${ARGS[@]}" || exit 1
  ;;
warm_stat)      # one process: 1 warm-up compile + N timed ones; N = 1 and N = 21
  warm_args
  for n in 1 21; do
    taskset -c 2 perf stat -x, -r 7 -e "$EV" -o "$RES/warm_stat_$n.csv" -- "$WF" --bench-warm "$n" "$IN" "$OUT/w.o" "${WARGS[@]}" > "$RES/warm_report_$n.txt" || exit 1
  done
  sha256sum "$OUT/w.o" "$OUT/o.o" > "$RES/warm_object.txt"
  ;;
warm_strace)
  warm_args
  strace -f -o "$RES/warm_strace_3.txt" "$WF" --bench-warm 3 "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  strace -f -k -o "$RES/warm_strace_k_1.txt" "$WF" --bench-warm 1 "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  ;;
warm_pf)
  warm_args
  taskset -c 2 perf record -q -e page-faults -c 1 -d -g -o /dev/shm/5673/pf.data -- "$WF" --bench-warm 3 "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  perf script -i /dev/shm/5673/pf.data -F time,addr,ip,sym 2>/dev/null > "$RES/warm_pf_3.txt"
  rm -f /dev/shm/5673/pf.data
  ;;
warm_prof)      # 1 warm-up + $3 timed compiles in one process, sampled
  warm_args
  perf record -q -e cycles -c 100003 --kernel-callchains -g -o /dev/shm/5673/prof.data -- taskset -c 2 "$WF" --bench-warm "$3" "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  perf report -i /dev/shm/5673/prof.data --stats 2>/dev/null | grep -E 'SAMPLE events|THROTTLE|LOST' > "$RES/warm_prof_stats.txt"
  perf script -i /dev/shm/5673/prof.data -F comm,ip,sym 2>/dev/null | "$W/bin/kbucket" buster-wf > "$RES/warm_prof_buckets.tsv"
  echo "reps $3" >> "$RES/warm_prof_stats.txt"
  rm -f /dev/shm/5673/prof.data
  ;;
*) echo "unknown step $STEP" >&2; exit 2 ;;
esac
