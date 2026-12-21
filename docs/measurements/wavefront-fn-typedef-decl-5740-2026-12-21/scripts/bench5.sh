#!/bin/bash
set -u
D=~/buster-fast-bench/5740-claude
cd /dev/shm/5740a
for arm in main2 mainfield head4 nowarm notile noboth main2 head4; do
  echo "== $arm sqlite $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/v/wf-$arm -c -w -I$D/in/sqlite $D/in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x 2>&1 >/dev/null | cut -d, -f1) lua $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/v/wf-$arm -c -w $(ls $D/in/lua/*.c) 2>&1 >/dev/null | cut -d, -f1)"
done
