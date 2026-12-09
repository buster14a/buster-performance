#!/bin/bash
# g2v23.sh (g2v21.sh over bin23/: main 673172463 against the G2 follow-up head 9e49a6b2b): sqlite3.c's plain -c, user instructions (measure-compile's median of 3), for every binary in bin23/, in two
# orders, then each binary's plain -c object and its hash (run under exclusive.sh).
cd /dev/shm/g2-4252/bin23 || exit 1
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
names=$(ls | grep -v '\.' | sort)
for order in forward reverse; do
    list=$names
    [ $order = reverse ] && list=$(echo "$names" | sort -r)
    for name in $list; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "$order $name $out"
    done
done
for name in $names; do
    BUSTER_TEST_TAPE_BAILS=/dev/shm/g2-4252/bin23/$name.bails taskset -c 2 ./$name "${options[@]}" -o /dev/shm/g2-4252/bin23/$name.o
    echo "$name exit $? bails $(cat /dev/shm/g2-4252/bin23/$name.bails 2>/dev/null | wc -l) tape $(readelf -p .comment /dev/shm/g2-4252/bin23/$name.o | grep -c 'buster tape')"
done
sha256sum *.o
