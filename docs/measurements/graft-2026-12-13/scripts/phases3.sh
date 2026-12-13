#!/bin/bash
# buster#4991: graft's phases on sqlite3.c, one line per build. Run under exclusive.sh.   phases3.sh [SUFFIX]
R=~/buster-fast-bench/4991-claude; BIN=$R/bin; W=/dev/shm/graft-4991
G=$BIN/buster-wf-graft$1; C=$BIN/buster-wf-cc$1
D=$W/ph; rm -rf $D; mkdir -p $D/cache; cp ~/buster-fast-bench/wf-corpus/sqlite/sqlite3.c ~/buster-fast-bench/wf-corpus/sqlite/sqlite3.h ~/buster-fast-bench/wf-corpus/sqlite/sqlite3ext.h $D/
cd $D; sleep 0.05
run() { taskset -c 2 $G --graft-dir $D/cache --graft-stats "$@" -c -w sqlite3.c -o g.o 2>&1 | cut -c1-175 | sed "s/^/$L: /"; }
L=first run
L=null run; run; run
L=stat run --graft-trust-stat; run --graft-trust-stat
for i in 1 2 3 4 5 6; do
  sed -i "s|^  if( z==0 ) return 0;.*|  if( z==0 ) return 0; (void)$i;|" sqlite3.c; sleep 0.03
  L=small$i run
done
L=null2 run; run
L=stat2 run --graft-trust-stat; run --graft-trust-stat
for i in 1 2 3; do
  sed -i "s|^  if( z==0 ) return 0;.*|  if( z==0 ) return 0; (void)1$i;|" sqlite3.c; sleep 0.03
  L=small-stat$i run --graft-trust-stat
done
for i in 1 2 3; do
  sed -i "s|/\*\*\* INSERT STACK UNION HERE \*\*\*/.*|/*** INSERT STACK UNION HERE ***/ (void)$i;|" sqlite3.c; sleep 0.03
  L=big$i run
done
sed -i "s|^#define SQLITE_CORE 1|#define SQLITE_CORE 1 /* x */|" sqlite3.c; sleep 0.03
L=outer run
taskset -c 2 $C -c -w sqlite3.c -o ref.o && cmp g.o ref.o && echo objects-identical
for i in 1 2 3; do perf stat -x, -e task-clock taskset -c 2 $C -c -w sqlite3.c -o ref.o 2>&1 | cut -d, -f1 | tr '\n' ' '; echo " ms wf-cc sqlite3.c"; done
