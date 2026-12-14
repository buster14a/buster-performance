#!/bin/bash
# prof5.sh: instructions:u samples (period 50021, under the kernel's throttle) of sqlite3.c's plain -c by bin5's v1 and
# v2 (2abda1111's parent and itself), 30 runs each, alternating; reported per symbol outside the lock (rep5.sh).
mkdir -p /dev/shm/g2-4252/prof5 && cd /dev/shm/g2-4252/prof5 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for r in $(seq 1 30); do
    for name in v1-89f90651d v2-2abda1111; do
        taskset -c 2 perf record -q -e instructions:u -c 50021 -o $name-$r.data /dev/shm/g2-4252/bin5/$name "${options[@]}" -o /dev/shm/g2-4252/prof5/$name.o 2>/dev/null
    done
done
ls *.data | wc -l
