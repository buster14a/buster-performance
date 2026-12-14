#!/bin/bash
# g2v.sh: sqlite3.c's plain -c, user instructions (measure-compile's median of 3), for every binary in bin/, in two
# orders (run under exclusive.sh).
cd /dev/shm/g2-4252/bin2 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
names=$(ls | grep -v '\.' | sort)
for order in forward reverse; do
    list=$names
    [ $order = reverse ] && list=$(echo "$names" | sort -r)
    for name in $list; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" -o /dev/shm/g2-4252/bin2/$name.o 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "$order $name $out"
    done
done
sha256sum *.o
