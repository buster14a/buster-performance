#!/bin/bash
# prof4.sh: instructions:u samples (period 1009) of sqlite3.c's plain -c by bin4's base and head, 5 runs each,
# for a per-symbol comparison (recorded under exclusive.sh; reported outside it).
cd /dev/shm/g2-4252/bin4 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for name in base head; do
    for r in 1 2 3 4 5; do
        taskset -c 2 perf record -q -e instructions:u -c 1009 -o /dev/shm/g2-4252/bin4/$name-$r.data ./$name "${options[@]}" -o /dev/shm/g2-4252/bin4/$name.prof.o 2>/dev/null
    done
done
ls -la /dev/shm/g2-4252/bin4/*.data | wc -l
