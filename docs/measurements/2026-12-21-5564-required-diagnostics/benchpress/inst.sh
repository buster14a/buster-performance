#!/bin/bash
for u in "-Iin in/sqlite3.c" "-Iin/lua in/lua/lvm.c" "-Iin/lua in/lua/lparser.c" "-Iin/lua in/lua/lstrlib.c"; do
  for a in base head; do
    printf "%-28s %s " "$u" $a
    taskset -c 2 perf stat -x, -e instructions:u,branches:u,branch-misses:u -r 10 ./cc-$a -c $u -o /dev/shm/5564/i.o 2>&1 >/dev/null | awk -F, "{printf \"%s=%s \", \$3, \$1}"; echo
  done
done
