#!/usr/bin/env bash
# Per-function cycles, instructions and branch misses for sqlite3.c (fresh processes, CPU 2).
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/prof2"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
for ev in cycles:u instructions:u branch-misses:u; do
  tag=${ev%%:*}
  case $tag in cycles) per=20011;; instructions) per=40009;; *) per=211;; esac
  perf record -q -e $ev -c $per -o /dev/shm/memo_perf.data -- taskset -c 2 bash -c "for i in \$(seq 30); do $ROOT/bin/base/buster-wf-cc-p0 -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_p.o; done" > "$OUT/record_$tag.txt" 2>&1
  perf report -i /dev/shm/memo_perf.data --no-children --sort symbol --stdio -F overhead,sample,symbol 2>/dev/null | grep -v "^#" | grep -v "^$" > "$OUT/report_$tag.txt"
done
rm -f /dev/shm/memo_perf.data /dev/shm/memo_p.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
