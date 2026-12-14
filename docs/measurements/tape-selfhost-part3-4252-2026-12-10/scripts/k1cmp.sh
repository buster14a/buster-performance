#!/bin/bash
# k1cmp.sh (under exclusive.sh on the 9700X): planted fault K1 (front_raw_names_open's lazy scan emptied: every lazy
# macro's hint "no") against the head it was planted in (binp3/head, 2b971a0e8's tree), on the two units that include
# the intrinsic headers with the frozen corpus's headers: plain -c, --tape-pipe, -g, -g --tape-pipe and -S; each
# output compared byte for byte, and the tape's bails counted.
cd /dev/shm/g2-4252/var || exit 1
K=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
corpus=(--predefines "$K/provenance/gnu17-pinned-predefines.txt" --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem "$K/headers/usr/lib/clang/23/include" -isystem "$K/headers/usr/local/include" -isystem "$K/headers/usr/include")
mkdir -p k1cmp
for unit in intrinsics immintrin-only; do
    for name in head K1; do
        bin=./K1; [ $name = head ] && bin=../binp3/head
        for mode in plain pipe g gpipe S; do
            extra=(-c); out=k1cmp/$name-$unit-$mode.o
            case $mode in pipe) extra=(-c --tape-pipe);; g) extra=(-c -g);; gpipe) extra=(-c -g --tape-pipe);; S) extra=(-S); out=k1cmp/$name-$unit-$mode.s;; esac
            rm -f k1cmp/$name-$unit-$mode.bails
            BUSTER_TEST_TAPE_BAILS=k1cmp/$name-$unit-$mode.bails timeout -k 5 120 $bin "${extra[@]}" "${corpus[@]}" ../$unit.c -o $out
            echo "$name $unit $mode exit $? bails $(cat k1cmp/$name-$unit-$mode.bails 2>/dev/null | wc -l)"
        done
    done
    for mode in plain pipe g gpipe S; do
        ext=o; [ $mode = S ] && ext=s
        cmp -s k1cmp/head-$unit-$mode.$ext k1cmp/K1-$unit-$mode.$ext && echo "$unit $mode same" || echo "$unit $mode DIFFERS"
    done
done
sha256sum k1cmp/*
