#!/bin/bash
# g2prof20b.sh: per-symbol instructions:u samples (period 100003, under the 63,300/s cap) over 400 plain -c compiles of sqlite3.c for bin20's main and head (run under exclusive.sh).
cd /dev/shm/g2-4252/bin20 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
export SQ=$sqlite
for name in main head; do
    perf record -q -e instructions:u -c 100003 -o /dev/shm/g2-4252/prof2-$name.data -- taskset -c 2 bash -c 'for i in $(seq 400); do ./'$name' -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQ $SQ/sqlite3.c -o /dev/shm/g2-4252/prof2.o || exit 1; done'
    echo "$name exit $?"
done
