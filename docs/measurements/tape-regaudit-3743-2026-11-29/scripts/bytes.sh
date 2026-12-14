#!/bin/bash
# bytes.sh A B: every corpus unit (sqlite3.c, shell.c, the repository's C tests, c-testsuite) compiled by the plain
# harnesses A and B, for PIC and without; the objects compared. Prints the units whose objects differ and a count.
W=$(cd "$(dirname "$0")" && pwd)
a=$1; b=$2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd "$W" && mkdir -p bytes
common=(--features "$W/features.txt" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
{ echo $C/sqlite/sqlite3.c; echo $C/sqlite/shell.c; cat repo-tests.txt ctest-list.txt; } > bytes/units.txt
same=0; different=0; neither=0
while read -r unit; do
    extra=(); case $unit in *sqlite*) extra=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite) ;; esac
    for mode in --pic-only --no-pic-only; do
        rm -f bytes/a.o bytes/b.o
        "$W/bin/regaudit-$a" "${common[@]}" "${extra[@]}" $mode -o bytes/a.o "$unit" > /dev/null 2>&1
        "$W/bin/regaudit-$b" "${common[@]}" "${extra[@]}" $mode -o bytes/b.o "$unit" > /dev/null 2>&1
        if [ ! -e bytes/a.o ] && [ ! -e bytes/b.o ]; then neither=$((neither + 1))
        elif cmp -s bytes/a.o bytes/b.o; then same=$((same + 1))
        else different=$((different + 1)); echo "differs: $unit $mode"; fi
    done
done < bytes/units.txt
echo "bytes: $same objects the same, $different different, $neither not written by either"
