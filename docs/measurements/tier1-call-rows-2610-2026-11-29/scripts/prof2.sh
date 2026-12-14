#!/bin/bash
D=$HOME/buster-fast-bench/2610-claude; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/prof2
mkdir -p "$OUT"
for i in 1 2 3; do
  taskset -c 2 perf record -q -e instructions:u -c 50021 -o "$OUT/head6-$i.data" "$D/head6/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o /tmp/2610-claude-head6.o 2> /dev/null
done
