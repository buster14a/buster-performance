#!/bin/bash
# oracle.sh NAME: the corpus's objects by the plain harness NAME, each unit for PIC and without: sqlite3.c and shell.c
# with the 9700X job's options, the repository's tests/**/*.c (tree/ at main), c-testsuite's single-exec programs.
# results/objs-NAME.txt: a line a unit and mode: the unit, the mode, the harness's status, the object's sha1 (or -).
W=$(cd "$(dirname "$0")" && pwd)
name=$1
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd "$W" && mkdir -p results objs
( cd tree && find tests -name '*.c' | sort | sed "s|^|$W/tree/|" ) > objs/units.txt
ls "$W"/c-testsuite/tests/single-exec/*.c >> objs/units.txt
export W C name
one() {
    src=$1; mode=$2; flag=--pic-only; [ "$mode" = no-pic ] && flag=--no-pic-only
    o=/dev/shm/upper-$name-$BASHPID.o; rm -f $o
    timeout -k 2 20 "$W/bin/regaudit-$name" --features "$W/features.txt" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -I"$(dirname "$src")" $flag -o $o "$src" > /dev/null 2>&1; st=$?
    if [ -s $o ]; then h=$(sha1sum < $o | cut -c1-40); else h=-; fi
    rm -f $o
    echo "${src#$W/} $mode $st $h"
}
export -f one
{
    for mode in pic no-pic; do
        xargs -a objs/units.txt -P 8 -n 32 bash -c 'for s in "$@"; do one "$s" '$mode'; done' _
    done
    for f in sqlite3.c shell.c; do for mode in pic no-pic; do
        flag=--pic-only; [ "$mode" = no-pic ] && flag=--no-pic-only
        o=/dev/shm/upper-$name-sq.o; rm -f $o
        timeout -k 5 300 "$W/bin/regaudit-$name" --features "$W/features.txt" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $flag -o $o $C/sqlite/$f > /dev/null 2>&1; st=$?
        echo "sqlite/$f $mode $st $( [ -s $o ] && sha1sum < $o | cut -c1-40 || echo -)"; rm -f $o
    done; done
} | sort > results/objs-$name.txt
awk '{ n += 1; if ($4 != "-") w += 1 } END { printf "objs-'$name': %d lines, %d objects written\n", n, w }' results/objs-$name.txt
