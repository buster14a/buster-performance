#!/bin/bash
set -euo pipefail
mkdir -p results/sql
flags=(-O2 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$SQLITE_DIR")
./lock.sh timeout 90 "$CLANG" "${flags[@]}" -c "$SQLITE_DIR/shell.c" -o results/sql/shell.o
./lock.sh timeout 150 "$CLANG" "${flags[@]}" -march=znver5 -c "$SQLITE_DIR/sqlite3.c" -o results/sql/clang.o
for build in base head clang; do
    obj=results/sqlite3-znver5--$build.o
    if [[ $build == clang ]]; then obj=results/sql/clang.o; fi
    ./lock.sh timeout 90 "$CLANG" results/sql/shell.o "$obj" -lm -lz -lpthread -ldl -o "results/sql/$build"
    for script in core extensions dotcommands files; do
        directory="results/sql/$build-$script"
        mkdir -p "$directory"
        (cd "$directory"
         status=0
         ../../../lock.sh timeout 60 "../$build" :memory: < "../../../src/tests/sqlite/$script.sql" > output 2>diagnostics || status=$?
         test "$status" -le 1
         echo "$status" > status)
    done
done
for script in core extensions dotcommands files; do
    cmp "results/sql/base-$script/output" "results/sql/clang-$script/output"
    cmp "results/sql/head-$script/output" "results/sql/clang-$script/output"
    cmp "results/sql/head-$script/status" "results/sql/clang-$script/status"
    sha256sum "results/sql/head-$script/output"
done
