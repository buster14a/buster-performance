#!/bin/bash
cd "$(dirname "$0")"
mkdir -p /dev/shm/5564
for u in "-I../in ../in/sqlite3.c" "-I../in/lua ../in/lua/lvm.c" "-I../in/lua ../in/lua/lparser.c" "-I../in/lua ../in/lua/lstrlib.c" "-I../in/lua ../in/lua/lcode.c"; do
  ./cc-base-p0 -c $u -o /dev/shm/5564/a.o && ./cc-head-p0 -c $u -o /dev/shm/5564/b.o || { echo "compile failed: $u"; exit 1; }
  cmp -s /dev/shm/5564/a.o /dev/shm/5564/b.o && same=identical || same=DIFFER
  for a in base head head2 nodc; do
    printf "%-30s %-5s %s " "$u" $a $same
    taskset -c 2 perf stat -x, -e instructions:u,branches:u -r 10 ./cc-$a-p0 -c $u -o /dev/shm/5564/i.o 2>&1 >/dev/null | awk -F, '{printf "%s=%s ", $3, $1}'; echo
  done
done
