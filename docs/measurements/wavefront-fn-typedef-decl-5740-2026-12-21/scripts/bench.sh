#!/bin/bash
set -u
cd ~/buster-fast-bench/5740-claude
D=$PWD
mkdir -p /dev/shm/5740a /dev/shm/5740b
./wf-head -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740b/s.o || { echo "head compile failed"; exit 1; }
./wf-main -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o || { echo "main compile failed"; exit 1; }
cmp /dev/shm/5740a/s.o /dev/shm/5740b/s.o && echo "sqlite objects identical"
B=$(stat -c %s in/sqlite/sqlite3.c)
./wf_bench --reps 31 --bytes $B --raw sqlite.raw --pair -- main ./wf-main -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o ::: head ./wf-head -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740b/s.o
echo "sqlite exit $?"
LB=$(cat in/lua/*.c | wc -c)
(cd /dev/shm/5740a && $D/wf-main -c -w $D/in/lua/*.c) && (cd /dev/shm/5740b && $D/wf-head -c -w $D/in/lua/*.c) && for f in /dev/shm/5740a/*.o; do cmp -s $f /dev/shm/5740b/$(basename $f) || echo "lua differs $f"; done
./wf_bench --reps 31 --bytes $LB --raw lua.raw -C /dev/shm/5740a --pair -- main $D/wf-main -c -w $(ls $D/in/lua/*.c) ::: head $D/wf-head -c -w $(ls $D/in/lua/*.c)
echo "lua exit $?"
