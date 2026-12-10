#!/bin/bash
# var4m.sh (under exclusive.sh on the 9700X): sqlite3.c's plain -c user instructions (measure-compile's median of 3)
# for main, head, R (range designators off) and Rfix2 (head with tape_cc_constant_token always inlined), both orders.
cd /dev/shm/g2-4252 || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
list="binp3/main binp3/head var/R var/Rfix2"
for order in forward reverse; do
    names=$list
    [ $order = reverse ] && names=$(echo $list | tr ' ' '\n' | tac | tr '\n' ' ')
    for name in $names; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "sqlite $order $name $out"
    done
done
