#!/bin/bash
# #2610: where the rows' solution costs the Tier 1 compile, by sampled user instructions of each compiler.
D=$HOME/buster-fast-bench/2610-claude; SQ=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite; OUT=$D/prof
mkdir -p "$OUT"
for side in base2 head4; do
  for i in 1 2 3; do
    taskset -c 2 perf record -q -e instructions:u -c 200003 -o "$OUT/$side-$i.data" "$D/$side/build/compiler" --tier1 --lanes 1 -c "$SQ/sqlite3.c" -o "/tmp/2610-claude-$side.o" 2> /dev/null
  done
done
