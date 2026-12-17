#!/bin/sh
# #5372: instructions:u, base a00a9e09 vs head, two interleaved rounds, CPU 2.
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658; K=~/buster-fast-bench/4961-fable52/corpora
SQ="-DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION"
cd /dev/shm && mkdir -p 5372-pd && cd 5372-pd
for r in 1 2; do for t in base head; do
  B=/dev/shm/wf_gates_5372_$t/buster-wf-cc
  v=$(taskset -c 2 perf stat -x, -r 3 -e instructions:u $B -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $K/lua-src/lvm.c -o x.o 2>&1 >/dev/null | grep instructions | cut -d, -f1)
  l=$(taskset -c 2 perf stat -x, -r 3 -e instructions:u $B -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $(ls $K/lua-src/*.c | grep -v "/lua.c\|/luac.c\|onelua") 2>&1 >/dev/null | grep instructions | cut -d, -f1)
  q=$(taskset -c 2 perf stat -x, -r 3 -e instructions:u $B -w -I$C/sqlite $SQ -c $C/sqlite/sqlite3.c -o x.o 2>&1 >/dev/null | grep instructions | cut -d, -f1)
  echo "round $r $t lvm.c $v lua-batch $l sqlite3.c $q"
done; done
cd / && rm -rf /dev/shm/5372-pd
