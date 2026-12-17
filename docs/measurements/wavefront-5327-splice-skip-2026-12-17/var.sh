#!/bin/bash
D=$HOME/buster-fast-bench/5327-claude
CORP=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
for b in "$D/tmp-base/buster-wf" "$D/tmp-new/buster-wf" "$D/v2/buster-wf"; do
  echo "== $b"
  taskset -c 2 "$b" --perf-stages 3 "$CORP/sqlite/sqlite3.c" /dev/shm/5327-v.o -w -I"$CORP/sqlite" 2>&1 | grep -E "^(LEX|PP|READ)" | head -3
done
rm -f /dev/shm/5327-v.o
