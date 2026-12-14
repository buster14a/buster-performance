#!/usr/bin/env bash
# Baseline: perf-stages and a function-level profile of sqlite3.c (warm loop), CPU 2.
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/prof1"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
taskset -c 2 bin/base/buster-wf --perf-stages 5 $C/sqlite3.c /dev/shm/memo_ps.o -w -I$C > "$OUT/stages.txt" 2>&1
bin/base/buster-wf --help > "$OUT/help.txt" 2>&1
# fresh-process profile, 40 compiles
perf record -q -e cycles:u -c 20011 -o /dev/shm/memo_perf.data -- taskset -c 2 bash -c "for i in \$(seq 40); do $ROOT/bin/base/buster-wf-cc-p0 -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_p.o; done" > "$OUT/record.txt" 2>&1
perf report -i /dev/shm/memo_perf.data --no-children --sort symbol --stdio 2>/dev/null > "$OUT/report_sym.txt"
head -120 "$OUT/report_sym.txt" | grep -v "^#" | grep -v "^$" > "$OUT/report_top.txt"
rm -f /dev/shm/memo_perf.data /dev/shm/memo_p.o /dev/shm/memo_ps.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
