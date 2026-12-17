#!/bin/bash
D=$HOME/buster-fast-bench/5327-claude
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
echo "[pre] loadavg=$(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -n 5
for round in 1 2 3; do
  for v in base new; do
    echo "== $v round $round"
    taskset -c 2 "$D/tmp-$v/buster-wf" --perf-stages 7 "$CORP/sqlite/sqlite3.c" /dev/shm/5327-claude-$v.o -w -I"$CORP/sqlite" 2>&1 | grep -E "^(STAGE|LEX|PP|SUM_STAGES|Pass)"
  done
done
cmp /dev/shm/5327-claude-base.o /dev/shm/5327-claude-new.o && echo "sqlite3.o identical"
rm -f /dev/shm/5327-claude-*.o
echo "[post] loadavg=$(cat /proc/loadavg)"
