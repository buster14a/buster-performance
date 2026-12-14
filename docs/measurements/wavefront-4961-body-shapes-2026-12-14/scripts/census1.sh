#!/usr/bin/env bash
set -uo pipefail
ROOT="$HOME/buster-fast-bench/4961-memo-claude"
CLANG="$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
OUT="$ROOT/out/census1"; mkdir -p "$OUT" "$ROOT/bin/census"
cd "$ROOT"
{ date -u; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } > "$OUT/before.txt"
S="$ROOT/src/census"
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_REPLAY_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o bin/census/buster-wf-replay -lm &
"$CLANG" -O3 -g -march=znver5 -fno-strict-aliasing -Wall -Wextra -Werror -DBUSTER_WF_MEMO_CENSUS=1 -D_exit=exit -I"$S/src" "$S/tools/wavefront/wf_driver.c" -o bin/census/buster-wf-memo -lm &
wait
for i in 1 2 3; do
  taskset -c 2 bin/census/buster-wf-replay -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_r.o > "$OUT/replay_sqlite_$i.txt" 2>&1
done
cmp /dev/shm/memo_r.o <(bin/base/buster-wf -c -w -I$C $C/sqlite3.c -o /dev/stdout 2>/dev/null) > "$OUT/cmp.txt" 2>&1 || true
bin/base/buster-wf -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_b.o; cmp /dev/shm/memo_r.o /dev/shm/memo_b.o && echo SAME >> "$OUT/cmp.txt"
WF_MC_DUMP="$OUT/units_sqlite.txt" taskset -c 2 bin/census/buster-wf-memo -c -w -I$C $C/sqlite3.c -o /dev/shm/memo_r.o > "$OUT/memo_sqlite.txt" 2>&1
rm -f /dev/shm/memo_r.o /dev/shm/memo_b.o
{ date -u; cat /proc/loadavg; } > "$OUT/after.txt"
