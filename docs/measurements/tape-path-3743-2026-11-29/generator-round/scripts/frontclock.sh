#!/bin/bash
# frontclock.sh: the front alone (fronth/front_main.c over src-k2) with its section clocks, on sqlite3.c and on its
# preprocessed text; then the front alone under perf stat on both (no clocks). One hold.
W=$(cd "$(dirname "$0")" && pwd); cd "$W"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
H=(--predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c)
export FEATURES=$W/features.txt
for f in sqlite3 preprocessed; do
  if [ $f = sqlite3 ]; then A=("${H[@]}"); else A=(periodic/sq.c); fi
  echo "== $f: the sections' clocks (time-stamp ticks a compile)"
  taskset -c 2 bin/front-clock "${A[@]}" --repeat 31 --summary 2>&1 | grep -E '^clock|^status|^tokens' | tr ')' '\n' | sed 's/^ *//' | cut -c1-150
  echo "== $f: the front alone, 20 processes"
  taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branch-misses:u,cycles:k bin/front-plain "${A[@]}" 2>&1 | grep -E 'cycles:u|instructions:u|branch-misses|cycles:k|elapsed' | cut -c1-70
  echo "== $f: the census"
  taskset -c 2 bin/front-census "${A[@]}" --summary 2>&1 | grep -E '^count|^macros' | cut -c1-160
done
