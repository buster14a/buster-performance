#!/usr/bin/env bash
# usage: stages.sh CORPUS   the stock driver's stage counters (warm, 5 repetitions), for the body stage's cycles.
set -uo pipefail
ROOT="$HOME/buster-fast-bench/replay-main-claude"
. "$ROOT/scripts/corp.sh"
c="$1"
OUT="$ROOT/out/$c"; mkdir -p "$OUT"
T=/dev/shm/replay-main-claude; mkdir -p "$T"
args_for "$c" "$T/st_$c.o"
# --perf-stages REPS IN OUT [flags...]: the input is the argument before -o, the flags are the rest.
n=${#ARGS[@]}; in="${ARGS[$((n-3))]}"; fl=("${ARGS[@]:0:$((n-3))}")
taskset -c 2 "$ROOT/bin/buster-wf" --perf-stages 5 "$in" "$T/st_$c.o" "${fl[@]}" > "$OUT/stages.txt" 2>&1; echo "exit $?" >> "$OUT/stages.txt"
rm -f "$T/st_$c.o"
head -16 "$OUT/stages.txt"; tail -1 "$OUT/stages.txt"
