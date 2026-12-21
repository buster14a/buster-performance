#!/bin/bash
cd ~/buster-fast-bench/5606-claude || exit 1
./wf-cc-base -c -w -Isq sq/sqlite3.c -o /dev/shm/5606-base.o || exit 1
./wf-cc-head -c -w -Isq sq/sqlite3.c -o /dev/shm/5606-head.o || exit 1
cmp /dev/shm/5606-base.o /dev/shm/5606-head.o && echo "objects identical"
./wf_bench --reps 31 --bytes $(stat -c %s sq/sqlite3.c) --raw pair.raw --pair -- base ./wf-cc-base -c -w -Isq sq/sqlite3.c -o /dev/shm/5606-a.o ::: head ./wf-cc-head -c -w -Isq sq/sqlite3.c -o /dev/shm/5606-b.o
status=$?
rm -f /dev/shm/5606-*.o
echo "pair exit $status"
