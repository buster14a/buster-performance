#!/usr/bin/env bash
# Does the engine run faster when statements of one shape arrive together? Same statements, three orders.
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
OUT="$ROOT/out/synth-order"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
for v in sorted grouped shuffled; do
  taskset -c 2 bin/base/buster-wf --perf-stages 7 synth/syn_$v.c /dev/shm/memo_syn.o -w > "$OUT/stages_$v.txt" 2>&1
done
rm -f /dev/shm/memo_syn.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
for v in sorted grouped shuffled; do echo "== $v"; grep -E "^=== PERF|uninstrumented|^FUNC_BODY|^LEX|^INTERN|^PP |^ENCODE|^SUM" "$OUT/stages_$v.txt"; done
