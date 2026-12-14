#!/bin/bash
# corpus.sh NAME TAG: the audit harness NAME over sqlite3.c, shell.c, test-tape, the repository's C tests and
# c-testsuite, with the free sets as the product leaves them (REGAUDIT_NO_RESET); the logs go to logs/TAG-*.log.
W=$(cd "$(dirname "$0")" && pwd)
name=$1; tag=$2
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
cd "$W"
H=(timeout -k 5 600 "$W/bin/regaudit-$name" --features "$W/features.txt" --predefines $C/provenance/gnu17-pinned-predefines.txt -isystem $C/headers/usr/lib/clang/23/include -isystem $C/headers/usr/local/include -isystem $C/headers/usr/include)
export REGAUDIT_NO_RESET=1
"${H[@]}" -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$C/sqlite $C/sqlite/sqlite3.c $C/sqlite/shell.c > logs/$tag-sqlite.log 2>&1
timeout -k 5 300 "$W/bin/regaudit-$name" --test-tape > logs/$tag-tape.log 2>&1
"${H[@]}" --list repo-tests.txt > logs/$tag-repo.log 2>&1
ls c-testsuite/tests/single-exec/*.c > ctest-list.txt
"${H[@]}" --list ctest-list.txt > logs/$tag-ctest.log 2>&1
for f in sqlite tape repo ctest; do
    echo "== $f: $(grep '^regaudit: [0-9]* units' logs/$tag-$f.log)"
    grep "^regcheck" logs/$tag-$f.log | grep -v "handed out" | cut -d: -f2 | sort | uniq -c
done
