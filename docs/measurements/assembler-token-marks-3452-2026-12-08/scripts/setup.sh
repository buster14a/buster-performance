#!/bin/bash
# setup.sh COMMIT: ~/buster-fast-bench/3452-claude-epic with a clone at COMMIT (the 3450 directory's, moved), two build
# trees cloned from it, Lua's sources and the inputs: sqlite3.c by gcc and clang -O2 -S in both syntaxes, lvm.c by clang.
set -uo pipefail
D=~/buster-fast-bench/3452-claude-epic
cd "$D" || exit 1
export EXCLUSIVE_OWNER=claude-epic-3452 EXCLUSIVE_TITLE='Phase C/D scalar-route work #2924' EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3452
L=~/buster-fast-bench/exclusive.sh
rm -f setup.status
{
    if [ ! -d base ]; then mv ../3450-claude-epic/base base || exit 1; fi
    if [ ! -d lua-5.4.8 ]; then mv ../3450-claude-epic/lua-5.4.8 lua-5.4.8 || exit 1; fi
    git -C base fetch -q origin main && git -C base checkout -q --detach "$1" || exit 1
    git -C base rev-parse HEAD > base.commit
    for kind in a b; do
        if [ ! -d tree-$kind ]; then git clone -q --shared base tree-$kind || exit 1; fi
    done
    corpus=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
    sqlite=$corpus/sqlite
    mkdir -p inputs
    Q=(-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I"$sqlite" "$sqlite/sqlite3.c")
    [ -f inputs/sqlite3-gcc.s ] || $L timeout -k 5 500 gcc -O2 -S -o inputs/sqlite3-gcc.s "${Q[@]}" || exit 1
    [ -f inputs/sqlite3-gcc-intel.s ] || $L timeout -k 5 500 gcc -O2 -S -masm=intel -o inputs/sqlite3-gcc-intel.s "${Q[@]}" || exit 1
    [ -f inputs/sqlite3-clang.s ] || $L timeout -k 5 500 clang -O2 -S -o inputs/sqlite3-clang.s "${Q[@]}" || exit 1
    [ -f inputs/sqlite3-clang-intel.s ] || $L timeout -k 5 500 clang -O2 -S -masm=intel -o inputs/sqlite3-clang-intel.s "${Q[@]}" || exit 1
    [ -f inputs/lvm-clang.s ] || $L timeout -k 5 100 clang -O2 -S -o inputs/lvm-clang.s lua-5.4.8/src/lvm.c || exit 1
    [ -f inputs/lvm-gcc.s ] || $L timeout -k 5 100 gcc -O2 -S -o inputs/lvm-gcc.s lua-5.4.8/src/lvm.c || exit 1
    ls -l inputs; gcc --version | head -1; clang --version | head -1
} > setup.log 2>&1
status=$?
[ $status -eq 0 ] && echo ok > setup.status || echo "failure $status" > setup.status
