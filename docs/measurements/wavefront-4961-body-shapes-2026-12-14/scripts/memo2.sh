#!/usr/bin/env bash
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/memo2"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
for i in 1 2; do taskset -c 2 bin/sortc/buster-wf-memo -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_m.o > "$OUT/memo_sqlite_$i.txt" 2>&1; done
taskset -c 2 bin/sortc/buster-wf-memo -c -w -I$C $C/shell.c -o /dev/shm/memo_m.o > "$OUT/memo_shell.txt" 2>&1
taskset -c 2 bin/sortc/buster-wf-sort -c -w -I$C $C/shell.c -o /dev/shm/memo_m.o > "$OUT/sort_shell.txt" 2>&1
rm -f /dev/shm/memo_m.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
tail -16 "$OUT/memo_sqlite_2.txt"; grep -E "TOTAL|unit cycles" "$OUT/memo_shell.txt"; tail -6 "$OUT/sort_shell.txt"
