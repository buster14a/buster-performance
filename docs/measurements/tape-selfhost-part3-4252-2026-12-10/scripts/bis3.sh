#!/bin/bash
# bis3.sh (under exclusive.sh on the 9700X): sqlite3.c's plain -c user instructions (measure-compile's median of 3) for
# each bisect build of #4252 parts 2+3 (bis/<hash>, zen5 bundle settings) and binp3's main and head, forward and reverse.
cd /dev/shm/g2-4252 || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
list="bis/fbeb60f5b bis/10794993f bis/8441f772f bis/712c14977 bis/dda6a7d07 bis/5d0dcfb0e bis/8edbf4f04 bis/f4c1218cc bis/37f8f988c bis/3fee1727b bis/a4b13d53f bis/d85524c4d bis/629243914 binp3/main binp3/head"
for order in forward reverse; do
    names=$list
    [ $order = reverse ] && names=$(echo $list | tr ' ' '\n' | tac | tr '\n' ' ')
    for name in $names; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "$order $name $out"
    done
done
for name in $list; do
    taskset -c 2 ./$name "${options[@]}" -o /dev/shm/g2-4252/bis/o.o && echo "$name $(sha256sum < /dev/shm/g2-4252/bis/o.o | cut -c1-16)"
done
