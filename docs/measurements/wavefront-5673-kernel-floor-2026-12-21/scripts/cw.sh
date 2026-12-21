#!/usr/bin/env bash
# Whole-core census (buster#5673): counts and samples everything CPU 2 does while compiles run one after another from a
# posix_spawn loop pinned there, so each process's exit and the kernel's deferred work are included. A task's own
# counters stop before its address space is torn down (perf_event_exit_task), so perf stat of the task misses that.
# usage: cw.sh CORPUS STEP [RUNS]     (CORPUS "base": a program that only exits)
set -uo pipefail
W=$HOME/buster-fast-bench/5673-claude
C=$1; STEP=$2; N=${3:-10}
OUT=/dev/shm/5673/$C; mkdir -p "$OUT"; . "$W/corp.sh"
RES=$W/res/$C; mkdir -p "$RES"
CC=$W/bin/buster-wf-cc; WF=$W/bin/buster-wf; SP=$W/bin/spawnn2
EV=cycles:u,cycles:k,instructions:u,instructions:k,page-faults,context-switches
FR=$OUT/fr
if [ "$C" = base ]; then
  PROG=("$W/bin/exit0"); FPROG=("$W/bin/exit0"); FOPT=(); cd "$OUT"
else
  args_for "$C"; cd "$RUNDIR"
  PROG=("$CC" "${ARGS[@]}")
  # Fresh outputs: every run writes a new object (single units), or starts in a new directory (batches).
  FPROG=("$CC"); FOPT=(-s)
  for a in "${ARGS[@]}"; do if [ "$a" = "$OUT/o.o" ]; then FPROG+=("$FR/@@.o"); else FPROG+=("$a"); fi; done
  case "$C" in lua|musl) FOPT=(-d "$FR/r") ;; esac
  "${PROG[@]}" || exit 1
fi
record() { # NAME COMMAND...
  local name=$1; shift
  perf record -q -B -N --no-buildid-mmap -a -C 2 -e cycles -c 100003 -g -o /dev/shm/5673/cw.data -- taskset -c 2 "$@" || return 1
  perf report -i /dev/shm/5673/cw.data --stats 2>/dev/null | grep -E 'SAMPLE events|THROTTLE|LOST' > "$RES/cw_prof_${name}_stats.txt"
  perf script -i /dev/shm/5673/cw.data -F comm,ip,sym 2>/dev/null | "$W/bin/kbucket2" ALL > "$RES/cw_buckets_$name.tsv"
  echo "runs $N" >> "$RES/cw_prof_${name}_stats.txt"
  rm -f /dev/shm/5673/cw.data
}
case "$STEP" in
cw_stat)
  perf stat -a -C 2 -x, -r 7 -e "$EV" -o "$RES/cw_stat_ow.csv" -- taskset -c 2 "$SP" "$N" "${PROG[@]}" || exit 1
  if [ "$C" != base ]; then
    perf stat -a -C 2 -x, -r 7 --pre "rm -rf $FR; mkdir -p $FR" -e "$EV" -o "$RES/cw_stat_fresh.csv" -- taskset -c 2 "$SP" "${FOPT[@]}" "$N" "${FPROG[@]}" || exit 1
    rm -rf "$FR"
  else
    perf stat -a -C 2 -x, -r 5 -e "$EV" -o "$RES/cw_stat_idle_1s.csv" -- sleep 1
    perf stat -a -C 2 -x, -r 7 -e "$EV" -o "$RES/cw_stat_spawnn0.csv" -- taskset -c 2 "$SP" 0 "${PROG[@]}"
  fi
  echo "runs $N" > "$RES/cw_stat_runs.txt"
  ;;
cw_prof)
  record ow "$SP" "$N" "${PROG[@]}" || exit 1
  if [ "$C" != base ]; then
    rm -rf "$FR"; mkdir -p "$FR"
    record fresh "$SP" "${FOPT[@]}" "$N" "${FPROG[@]}" || exit 1
    rm -rf "$FR"
  fi
  ;;
cw_warm)   # N = 1 and N = 21 timed compiles in one process: the difference is 20 warm compiles
  WARGS=(); IN=""; skip=0
  for a in "${ARGS[@]}"; do
    if [ "$skip" = 1 ]; then skip=0; continue; fi
    case "$a" in -c) ;; -o) skip=1 ;; *.c) IN=$a ;; *) WARGS+=("$a") ;; esac
  done
  for n in 1 21; do
    perf stat -a -C 2 -x, -r 7 -e "$EV" -o "$RES/cw_warm_stat_$n.csv" -- taskset -c 2 "$WF" --bench-warm "$n" "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  done
  N=$3
  record warm "$WF" --bench-warm "$N" "$IN" "$OUT/w.o" "${WARGS[@]}" > /dev/null || exit 1
  ;;
*) echo "unknown step $STEP" >&2; exit 2 ;;
esac
