#!/bin/bash
# The two trees at COMMIT (main, and main with census.patch) with their Release builds (a lock hold each), c-testsuite
# at its pinned commit inside main's build/ as CI places it, and the file lists of the five corpora.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/lists $W/results/build
for t in main census; do
    if [ ! -d $W/$t ]; then git init -q $W/$t; fi
    git -C $W/$t fetch -q --depth 1 https://github.com/buster14a/buster $COMMIT
    git -C $W/$t checkout -q --detach $COMMIT
    git -C $W/$t rev-parse HEAD > $W/results/build/$t.commit
done
git -C $W/census apply $W/scripts/census.patch
git -C $W/census diff --stat > $W/results/build/census.diffstat
for t in main census; do
    (cd $W/$t && $LOCK timeout -k 15 540 ./build.sh --config Release) > $W/results/build/$t.log 2>&1
done
if [ ! -d $W/main/build/c-testsuite ]; then git init -q --template= $W/main/build/c-testsuite; fi
git -C $W/main/build/c-testsuite fetch -q --depth 1 https://github.com/c-testsuite/c-testsuite $CTS_COMMIT
git -C $W/main/build/c-testsuite checkout -q FETCH_HEAD
git -C $W/main/build/c-testsuite rev-parse HEAD > $W/results/build/c-testsuite.commit
# The lists, as each corpus's compiles name the files: tests/ and c-testsuite relative to main's tree (the
# differential's own spelling), the others absolute.
(cd $W/main && find tests -type f -name '*.c' | LC_ALL=C sort) > $W/lists/tests
(cd $W/main && find build/c-testsuite/tests/single-exec -type f -name '*.c' | LC_ALL=C sort) > $W/lists/cts
echo $SQLITE/sqlite3.c > $W/lists/sqlite
for u in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do echo $LUA/$u.c; done > $W/lists/lua
sed "s|^|$MUSL/|" $O/lists/musl.units > $W/lists/musl
wc -l $W/lists/*
echo setup-done
