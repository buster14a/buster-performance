#!/usr/bin/env bash
set -u
D=$HOME/buster-fast-bench/1213-claude
corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
w=/dev/shm/1213-claude/same
rm -rf $w; mkdir -p $w/o
cd $w/o
echo "env: CPATH=${CPATH-unset} C_INCLUDE_PATH=${C_INCLUDE_PATH-unset} SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH-unset} BUSTER vars: $(env | grep -o '^BUSTER[A-Z_]*' | tr '\n' ' ')"
args=(--lanes 1 -c --predefines $corpus/provenance/gnu17-pinned-predefines.txt --target=x86_64-linux-gnu -march=znver5 -std=gnu17 -nostdinc -isystem $corpus/headers/usr/lib/clang/23/include -isystem $corpus/headers/usr/local/include -isystem $corpus/headers/usr/include $corpus/sqlite/sqlite3.c)
one() {
    rm -f sqlite3.o $w/ru.txt
    $D/bin/rusage $w/ru.txt -- taskset -c 2 $D/bin/w-nowatch "${args[@]}" > /dev/null 2>&1
    echo "$1: obj $(sha256sum sqlite3.o | cut -c1-12) ru: $(cut -f1-6 $w/ru.txt)"
}
one "as is"
(export SOURCE_DATE_EPOCH=1792454400; one "SOURCE_DATE_EPOCH")
(unset CPATH C_INCLUDE_PATH; one "no CPATH")
(unset CPATH C_INCLUDE_PATH; export SOURCE_DATE_EPOCH=1792454400 LC_ALL=C; one "sampler env")
rm -rf $w
