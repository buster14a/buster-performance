#!/bin/bash
# g2nk-pre.sh (under exclusive.sh on the 9700X): sqlite3.c's plain -c user instructions (measure-compile's median of
# 3), both orders, for part 3's head cc56cdaae (head3), the kinds record's removal c3892e75a (nk), and 2b971a0e8's tree
# with (headvar) and without (AB) the record: does nk save what AB did?
cd /dev/shm/g2-4252/binnk || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
for order in forward reverse; do
    list="head3 nk headvar AB"
    [ $order = reverse ] && list="AB headvar nk head3"
    for name in $list; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "sqlite $order $name $out"
    done
done
for name in head3 nk; do taskset -c 2 ./$name "${options[@]}" -o $name-pre.o; done
cmp head3-pre.o nk-pre.o && echo "sqlite objects same"
