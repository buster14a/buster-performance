#!/usr/bin/env bash
# usage: ab.sh BASE HEAD  -- sqlite3.c object identity, perf-stages for both arms, paired cold timing at three placements
set -uo pipefail
BASE="$1"; HEAD="$2"
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/ab-$BASE-$HEAD"; mkdir -p "$OUT"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
bin/$BASE/buster-wf-cc-p0 -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_b.o
bin/$HEAD/buster-wf-cc-p0 -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_h.o
if cmp -s /dev/shm/memo_b.o /dev/shm/memo_h.o; then echo "sqlite3.o identical" > "$OUT/cmp.txt"; else echo "sqlite3.o DIFFERS" > "$OUT/cmp.txt"; fi
bin/$BASE/buster-wf-cc-p0 -c -w -I$C $C/shell.c -o /dev/shm/memo_b.o
bin/$HEAD/buster-wf-cc-p0 -c -w -I$C $C/shell.c -o /dev/shm/memo_h.o
if cmp -s /dev/shm/memo_b.o /dev/shm/memo_h.o; then echo "shell.o identical" >> "$OUT/cmp.txt"; else echo "shell.o DIFFERS" >> "$OUT/cmp.txt"; fi
for arm in $BASE $HEAD; do
  taskset -c 2 bin/$arm/buster-wf --perf-stages 5 $C/sqlite3.c /dev/shm/memo_ps.o -w -I$C > "$OUT/stages_$arm.txt" 2>&1
done
for p in 0 1040 2096; do
  bin/wf_bench --reps 15 --bytes 9507037 --raw "$OUT/pair_p$p.raw" --pair -- $BASE bin/$BASE/buster-wf-cc-p$p -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_b.o ::: $HEAD bin/$HEAD/buster-wf-cc-p$p -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_h.o > "$OUT/pair_p$p.txt" 2>&1
done
rm -f /dev/shm/memo_b.o /dev/shm/memo_h.o /dev/shm/memo_ps.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
cat "$OUT/cmp.txt"
for arm in $BASE $HEAD; do echo "== $arm"; sed -n '2p;5,16p' "$OUT/stages_$arm.txt"; done
for p in 0 1040 2096; do echo "== p$p"; tail -n 3 "$OUT/pair_p$p.txt"; done
