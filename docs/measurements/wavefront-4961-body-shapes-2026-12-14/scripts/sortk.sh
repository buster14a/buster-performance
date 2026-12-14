#!/usr/bin/env bash
# Re-lowering a tile's recorded units, one order a process. The census counts user cycles, instructions, branches and
# mispredicts inside the pass alone (perf_event_open, one group of four, never multiplexed).
# usage: sortk.sh NAME REPS -- compile arguments (run from the directory the arguments are relative to)
set -uo pipefail
NAME="$1"; REPS="$2"; shift 3
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
OUT="$ROOT/out/sort-keys/$NAME"; rm -rf "$OUT"; mkdir -p "$OUT"
BIN="$ROOT/bin/sortk/buster-wf-sort"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
for rep in $(seq "$REPS"); do
  for ps in o h s c l; do
    WF_SU_PASSES="$ps" taskset -c 2 "$BIN" "$@" -o /dev/shm/memo_sk.o > "$OUT/census_${ps}_$rep.txt" 2>&1
  done
done
rm -f /dev/shm/memo_sk.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
