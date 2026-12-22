#!/usr/bin/bash
# #5895: sqlite3.c at placement p16 again, 8 fresh copies an arm, for the one copy that read 3.8% slow
umask 077
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-5895 EXCLUSIVE_TITLE='Wavefront: #5895 exact head, p16 with 8 copies' EXCLUSIVE_LINK=https://github.com/buster14a/buster/pull/5927
"$HOME/buster-fast-bench/exclusive.sh" timeout -k 3 100 ./wf_bench --cpu 2 --reps 25 --copies 8 --copy-dir /dev/shm --pair -- main ./main-16 -c -w -I. sqlite3.c -o objects/r-m.o ::: head ./head-16 -c -w -I. sqlite3.c -o objects/r-h.o ::: main-again ./main-16 -c -w -I. sqlite3.c -o objects/r-n.o > gate16.log 2>&1
echo "exit $?" > progress16.txt
