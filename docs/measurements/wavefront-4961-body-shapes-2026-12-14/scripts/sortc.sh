#!/usr/bin/env bash
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/sortc"; mkdir -p "$OUT" "$ROOT/bin/sortc"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
S="$ROOT/src/sortc"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_FLAT=0 -DBUSTER_WF_SORT_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o bin/sortc/buster-wf-sort -lm
for i in 1 2 3; do
  taskset -c 2 bin/sortc/buster-wf-sort -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_s.o > "$OUT/sort_sqlite_$i.txt" 2>&1
done
bin/base/buster-wf -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_b.o; cmp /dev/shm/memo_s.o /dev/shm/memo_b.o && echo SAME > "$OUT/cmp.txt"
rm -f /dev/shm/memo_s.o /dev/shm/memo_b.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
cat "$OUT/cmp.txt"; for i in 1 2 3; do cat "$OUT/sort_sqlite_$i.txt"; done
