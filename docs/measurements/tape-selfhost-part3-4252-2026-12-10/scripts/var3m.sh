#!/bin/bash
# var3m.sh (under exclusive.sh on the 9700X): sqlite3.c's plain -c user instructions (measure-compile's median of 3) for
# main, head and head's G2 variants (var/: A per-attribute kinds update off, B per-declaration kinds record off, AB, R
# range designators off, P parameters' LOCAL_PARAM bit off, L __alignof__'s plain scan off, RPL), both orders; then the
# K1 fault's cost on the intrinsic units (perf stat -r 9) against main, fix and head.
cd /dev/shm/g2-4252 || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
corpus=(--predefines "$K/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$K/headers/usr/lib/clang/23/include" -isystem "$K/headers/usr/local/include" -isystem "$K/headers/usr/include")
list="binp3/main binp3/head var/A var/B var/AB var/R var/P var/L var/RPL"
for order in forward reverse; do
    names=$list
    [ $order = reverse ] && names=$(echo $list | tr ' ' '\n' | tac | tr '\n' ' ')
    for name in $names; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "sqlite $order $name $out"
    done
done
for unit in intrinsics.c immintrin-only.c; do
    for name in binp3/main binp3/fix binp3/head var/K1; do
        out=$(taskset -c 2 perf stat -x, -r 9 -e instructions:u,cycles:u ./$name -c "${corpus[@]}" "$unit" -o /dev/shm/g2-4252/var/u.o 2>&1 >/dev/null | grep -E 'instructions|cycles' | cut -d, -f1,3 | tr '\n' ' ')
        echo "$unit $name $out"
    done
done
