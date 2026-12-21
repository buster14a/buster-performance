#!/usr/bin/env bash
# usage: census.sh CORPUS RUN [EXTRA]   one census compile on CPU 2, with the object compared with the stock driver's.
set -uo pipefail
ROOT="$HOME/buster-fast-bench/replay-main-claude"
. "$ROOT/scripts/corp.sh"
c="$1"; i="$2"
OUT="$ROOT/out/$c"; mkdir -p "$OUT"
T=/dev/shm/replay-main-claude; mkdir -p "$T"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before_$i.txt"
args_for "$c" "$T/base_$c.o"
taskset -c 2 "$ROOT/bin/buster-wf" "${ARGS[@]}" > "$OUT/base_$i.txt" 2>&1; echo "base exit $?" >> "$OUT/base_$i.txt"
args_for "$c" "$T/replay_$c.o"
WF_RP_EXTRA="${3:-0}" taskset -c 2 "$ROOT/bin/buster-wf-replay" "${ARGS[@]}" > "$OUT/replay_$i.txt" 2>&1; echo "replay exit $?" >> "$OUT/replay_$i.txt"
{ sha256sum "$T/base_$c.o" "$T/replay_$c.o"; cmp "$T/base_$c.o" "$T/replay_$c.o" && echo SAME; } > "$OUT/cmp_$i.txt" 2>&1
rm -f "$T/base_$c.o" "$T/replay_$c.o"
{ date -u; cat /proc/loadavg; } > "$OUT/after_$i.txt"
tail -3 "$OUT/cmp_$i.txt"; grep -E "TOTAL|exit" "$OUT/replay_$i.txt" "$OUT/base_$i.txt"
