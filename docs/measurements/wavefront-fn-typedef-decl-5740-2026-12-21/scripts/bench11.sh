#!/bin/bash
set -u
cd ~/buster-fast-bench/5740-claude
D=$PWD
mkdir -p /dev/shm/5740a /dev/shm/5740i
B=$(stat -c %s in/sqlite/sqlite3.c)
./wf_bench --reps 31 --bytes $B --raw sqlite11.raw --pair -- main ./wf-main3 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740a/s.o.x ::: head ./wf-head9 -c -w -Iin/sqlite in/sqlite/sqlite3.c -o /dev/shm/5740i/s.o.x
LB=$(cat in/lua/*.c | wc -c)
./wf_bench --reps 31 --bytes $LB --raw lua11.raw -C /dev/shm/5740a --pair -- main $D/wf-main3 -c -w $(ls $D/in/lua/*.c) ::: head $D/wf-head9 -c -w $(ls $D/in/lua/*.c)
