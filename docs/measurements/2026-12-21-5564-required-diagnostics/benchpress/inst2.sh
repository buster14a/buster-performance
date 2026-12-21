#!/bin/bash
for u in "-Iin in/sqlite3.c" "-Iin/lua in/lua/lvm.c" "-Iin/lua in/lua/lparser.c" "-Iin/lua in/lua/lstrlib.c" "-Iin/lua in/lua/lcode.c"; do
  for a in base head2 vA vB vC vD; do
    printf "%-26s %-6s " "$u" $a
    taskset -c 2 perf stat -x, -e instructions:u,branches:u -r 3 ./cc-$a -c $u -o /dev/shm/5564/i.o 2>&1 >/dev/null | awk -F, "{printf \"%s=%s \", \$3, \$1}"; echo
  done
done
