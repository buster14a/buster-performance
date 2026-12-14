#!/bin/bash
# g2prof20.sh: per-symbol instructions:u samples (period 211) of sqlite3.c's plain -c for bin20's main and head, 3 runs each, interleaved (run under exclusive.sh).
cd /dev/shm/g2-4252/bin20 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for i in 1 2 3; do
    for name in main head; do
        perf record -q -e instructions:u -c 211 -o /dev/shm/g2-4252/prof-$name.$i.data -- taskset -c 2 ./$name "${options[@]}" -o /dev/shm/g2-4252/prof-$name.o > /dev/null 2>&1
        echo "$name $i exit $?"
    done
done
