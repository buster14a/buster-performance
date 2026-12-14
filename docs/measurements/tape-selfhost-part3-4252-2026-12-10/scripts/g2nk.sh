#!/bin/bash
# g2nk.sh (run under exclusive.sh on the 9700X): G2 for the parts 2+3 PR after the kinds record's removal, zen5 bundle
# settings, in /dev/shm/g2-4252/binnk: main 10c7d0acd (main), the #4748 fix on it af6d10b80 (fix), part 3's head
# cc56cdaae (head3), the removal on it c3892e75a (nk, the PR's tree), and for reference var/AB (2b971a0e8's tree without
# the record) and binp3/head (2b971a0e8's tree). sqlite3.c's plain -c user instructions (measure-compile's median of 3)
# in two orders; the intrinsic units' instructions:u and cycles:u (perf stat -r 9) for main, fix and nk; then each
# binary's sqlite3.c object, bails and the intrinsic units' piped and plain objects.
cd /dev/shm/g2-4252/binnk || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
sqlite=$K/sqlite
printf '%s  %s\n' 0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d "$sqlite/sqlite3.c" | sha256sum --check || exit 1
options=(-c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c")
corpus=(--predefines "$K/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$K/headers/usr/lib/clang/23/include" -isystem "$K/headers/usr/local/include" -isystem "$K/headers/usr/include")
sha256sum main fix head3 nk AB headvar
names="main fix head3 nk AB headvar"
for order in forward reverse; do
    list=$names
    [ $order = reverse ] && list="headvar AB nk head3 fix main"
    for name in $list; do
        out=$(taskset -c 2 ./$name measure-compile --runs 3 --instructions-baseline /dev/shm/g2-4252/compile-instructions.txt -- "${options[@]}" 2>&1 | grep -o "the default compile.s median is [0-9]* user instructions" | grep -o "[0-9][0-9]*")
        echo "sqlite $order $name $out"
    done
done
for unit in ../intrinsics.c ../immintrin-only.c; do
    for order in forward reverse; do
        list="main fix nk"
        [ $order = reverse ] && list="nk fix main"
        for name in $list; do
            out=$(taskset -c 2 perf stat -x, -r 9 -e instructions:u,cycles:u ./$name -c "${corpus[@]}" "$unit" -o /dev/shm/g2-4252/binnk/u.o 2>&1 >/dev/null | grep -E 'instructions|cycles' | cut -d, -f1,3 | tr '\n' ' ')
            echo "$(basename $unit) $order $name $out"
        done
    done
done
for name in $names; do
    rm -f $name.bails
    BUSTER_TEST_TAPE_BAILS=/dev/shm/g2-4252/binnk/$name.bails taskset -c 2 ./$name "${options[@]}" -o /dev/shm/g2-4252/binnk/$name.o
    echo "$name exit $? bails $(cat /dev/shm/g2-4252/binnk/$name.bails 2>/dev/null | wc -l) tape $(readelf -p .comment /dev/shm/g2-4252/binnk/$name.o | grep -c 'buster tape')"
done
for name in main fix nk; do
    for unit in intrinsics immintrin-only; do
        ./$name -c "${corpus[@]}" ../$unit.c -o $name-$unit.o; ./$name -c --tape-pipe "${corpus[@]}" ../$unit.c -o $name-$unit-pipe.o
        cmp -s $name-$unit.o $name-$unit-pipe.o && echo "$name $unit piped=plain" || echo "$name $unit piped DIFFERS"
    done
done
sha256sum *.o
