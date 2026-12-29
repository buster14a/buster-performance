#!/bin/bash
# instructions and cycles in user mode for four builds of both drivers: 2 runs each
cd "$(dirname "$0")"; ulimit -c 0
for r in 1 2; do for c in sqlite lua; do for d in cc opt; do for n in now-main now-head; do
  F="-O2"; [ $d = cc ] && F=""
  [ $c = sqlite ] && A="-Isqlite -c sqlite/sqlite3.c -o /dev/shm/t2cnt.o" || A=
  if [ $c = sqlite ]; then perf stat -x, -e instructions:u ./$n-$d $F $A 2> p.txt || { echo "FAILED $n-$d $c"; exit 1; }
  else perf stat -x, -e instructions:u bash -c 'n=$1; shift; for f in lua/src/*.c; do case $f in *lua.c|*luac.c) continue;; esac; ./$n "$@" -DLUA_USE_POSIX -Ilua/src -c $f -o /dev/shm/t2cnt.o || exit 1; done' x $n-$d $F 2> p.txt || { echo "FAILED $n-$d $c"; exit 1; }; fi
  echo "$c $d $n $(grep instructions p.txt | cut -d, -f1)"
done; done; done; done
rm -f /dev/shm/t2cnt.o; echo done
