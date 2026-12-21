#!/usr/bin/env bash
# Cycles a TSC tick while the stock driver compiles sqlite3.c on CPU 2: turns the census's ticks into cycles.
set -uo pipefail
ROOT="$HOME/buster-fast-bench/replay-main-claude"
. "$ROOT/scripts/corp.sh"
T=/dev/shm/replay-main-claude; mkdir -p "$T"
args_for sqlite "$T/tsc.o"
perf stat -r 5 -x, -e cycles,msr/tsc/,task-clock -o "$ROOT/out/tsc.txt" -- taskset -c 2 "$ROOT/bin/buster-wf" "${ARGS[@]}" > /dev/null 2>&1
rm -f "$T/tsc.o"; cat "$ROOT/out/tsc.txt"
