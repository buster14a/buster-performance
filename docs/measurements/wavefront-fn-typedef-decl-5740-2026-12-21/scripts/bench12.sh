#!/bin/bash
set -u
cd ~/buster-fast-bench/5740-claude
D=$PWD
rm -rf /dev/shm/5740a /dev/shm/5740j; mkdir -p /dev/shm/5740a /dev/shm/5740j
(cd /dev/shm/5740a && $D/wf-main3 -c -w $D/in/lua/*.c) && (cd /dev/shm/5740j && $D/wf-head10 -c -w $D/in/lua/*.c) && n=0 && for f in /dev/shm/5740a/*.o; do cmp -s $f /dev/shm/5740j/$(basename $f) || n=$((n+1)); done && echo "lua objects differing: $n"
./wf-head10 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740j/s.o.x && ./wf-main3 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x && cmp /dev/shm/5740a/s.o.x /dev/shm/5740j/s.o.x && echo "sqlite objects identical"
cd /dev/shm/5740a
for arm in main3 head10 main3 head10; do
  echo "== $arm sqlite $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/wf-$arm -c -w -I$D/in/sqlite $D/in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x 2>&1 >/dev/null | cut -d, -f1) lua $(taskset -c 2 perf stat -x, -e instructions:u -r 3 $D/wf-$arm -c -w $(ls $D/in/lua/*.c) 2>&1 >/dev/null | cut -d, -f1)"
done
cd $D
B=$(stat -c %s in/sqlite/sqlite3.c)
./wf_bench --reps 31 --bytes $B --raw sqlite12.raw --pair -- main ./wf-main3 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x ::: head ./wf-head10 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740j/s.o.x
LB=$(cat in/lua/*.c | wc -c)
./wf_bench --reps 31 --bytes $LB --raw lua12.raw -C /dev/shm/5740a --pair -- main $D/wf-main3 -c -w $(ls $D/in/lua/*.c) ::: head $D/wf-head10 -c -w $(ls $D/in/lua/*.c)
rm -rf /dev/shm/5740a /dev/shm/5740j
