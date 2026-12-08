#!/usr/bin/env bash
# prof.sh: where #4249's head spends more user instructions than base on a plain -c of sqlite3.c: perf record of
# instructions:u (one sample per 2000), 10 compiles each, pinned to CPU 2; per-symbol sample counts.
set -uo pipefail
D=~/buster-fast-bench/4249-claude
C=~/buster-fast-bench/1340-codex-20261124/corpus
A=(--predefines $C/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc
   -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include
   -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I $C/sqlite -c $C/sqlite/sqlite3.c)
mkdir -p $D/prof
for t in base head; do
  for i in $(seq 1 10); do
    perf record -q -c 2000 -e instructions:u -o $D/prof/$t-$i.data -- taskset -c 2 $D/bin-$t "${A[@]}" -o $D/obj/$t.o > /dev/null 2>&1
  done
done
for t in base head; do
  for i in $(seq 1 10); do perf report -q -i $D/prof/$t-$i.data --sort symbol -F overhead,sample,symbol --stdio 2>/dev/null; done |
    awk '{s=$2; $1=""; $2=""; sub(/^  /,""); n[$0]+=s} END{for (k in n) print n[k]"\t"k}' | sort -rn > $D/prof/$t.tsv
done
