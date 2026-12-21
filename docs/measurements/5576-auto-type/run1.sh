#!/bin/bash
set -u
D=~/buster-fast-bench/5576-claude
B=$D/bin
cd $D
export EXCLUSIVE_OWNER=claude-5576 EXCLUSIVE_TITLE="buster#5576 __auto_type: main vs head wf_bench" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/5576
for exe in wf-cc-base wf-cc-head; do
    $B/$exe -c -w $B/prefetch.c -o /dev/shm/5576-check-$exe.o || { echo "check $exe failed"; exit 1; }
done
SQ=$D/inputs/sqlite
BYTES=$(stat -c %s $SQ/sqlite3.c)
~/buster-fast-bench/exclusive.sh $B/wf_bench --reps 31 --bytes $BYTES --raw $D/sqlite.raw --pair -- base $B/wf-cc-base -c -w -I$SQ $SQ/sqlite3.c -o /dev/shm/5576-a.o ::: head $B/wf-cc-head -c -w -I$SQ $SQ/sqlite3.c -o /dev/shm/5576-b.o > $D/sqlite.out 2>&1
echo "sqlite status $?" >> $D/status.txt
BYTES=$(stat -c %s $B/prefetch.c)
~/buster-fast-bench/exclusive.sh $B/wf_bench --reps 101 --bytes $BYTES --raw $D/small.raw --pair -- base $B/wf-cc-base -c -w $B/prefetch.c -o /dev/shm/5576-sa.o ::: head $B/wf-cc-head -c -w $B/prefetch.c -o /dev/shm/5576-sb.o > $D/small.out 2>&1
echo "small status $?" >> $D/status.txt
cmp /dev/shm/5576-a.o /dev/shm/5576-b.o && echo "sqlite objects identical" >> $D/status.txt
echo done >> $D/status.txt
