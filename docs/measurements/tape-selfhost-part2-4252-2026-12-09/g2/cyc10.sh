#!/bin/bash
# cyc10.sh: cycles:u and instructions:u of sqlite3.c's plain -c (perf stat -r 15) for base, h2, h1 and h4, interleaved
# in 4 rounds of alternating order, pinned to CPU 2 (run under exclusive.sh).
cd /dev/shm/g2-4252/bin10 || exit 1
cp --reflink=never ../bin9/base . 2>/dev/null
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
names="base h2 h1 h4"
for name in $names; do taskset -c 2 ./$name "${options[@]}" -o /dev/shm/g2-4252/bin10/warm.o; done
for round in 1 2 3 4; do
    list=$names
    [ $((round % 2)) = 0 ] && list=$(echo $names | tr ' ' '\n' | tac | tr '\n' ' ')
    for name in $list; do
        BUSTER_EXIT_HELPER=0 taskset -c 2 perf stat -x, -r 15 -e cycles:u,instructions:u ./$name "${options[@]}" -o /dev/shm/g2-4252/bin10/cyc.o 2>&1 >/dev/null | awk -F, -v n=$name -v r=$round '{ printf "%s %s %s %s %s\n", r, n, $3, $1, $4 }'
    done
done
