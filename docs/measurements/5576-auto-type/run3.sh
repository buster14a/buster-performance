#!/bin/bash
set -u
D=~/buster-fast-bench/5576-claude
B=$D/bin
cd $D
export EXCLUSIVE_OWNER=claude-5576 EXCLUSIVE_TITLE="buster#5576 __auto_type: main vs head be14dbb wf_bench" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5576
for exe in wf-cc-base2 wf-cc-head3; do
    $B/$exe -c -w $B/prefetch.c -o /dev/shm/5576-check-$exe.o || { echo "check $exe failed"; exit 1; }
done
SQ=$D/inputs/sqlite
BYTES=$(stat -c %s $SQ/sqlite3.c)
~/buster-fast-bench/exclusive.sh $B/wf_bench --reps 31 --bytes $BYTES --raw $D/sqlite3r.raw --pair -- base $B/wf-cc-base2 -c -w -I$SQ $SQ/sqlite3.c -o /dev/shm/5576-a3.o ::: head $B/wf-cc-head3 -c -w -I$SQ $SQ/sqlite3.c -o /dev/shm/5576-b3.o > $D/sqlite3r.out 2>&1
echo "sqlite status $?" >> $D/status3.txt
BYTES=$(stat -c %s $B/prefetch.c)
~/buster-fast-bench/exclusive.sh $B/wf_bench --reps 101 --bytes $BYTES --raw $D/small3.raw --pair -- base $B/wf-cc-base2 -c -w $B/prefetch.c -o /dev/shm/5576-sa3.o ::: head $B/wf-cc-head3 -c -w $B/prefetch.c -o /dev/shm/5576-sb3.o > $D/small3.out 2>&1
echo "small status $?" >> $D/status3.txt
cmp /dev/shm/5576-a3.o /dev/shm/5576-b3.o && echo "sqlite objects identical" >> $D/status3.txt
echo done >> $D/status3.txt
