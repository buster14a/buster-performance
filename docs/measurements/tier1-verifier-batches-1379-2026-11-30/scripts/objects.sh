#!/bin/bash
# Issue 1379: both compilers' objects of sqlite3.c and Lua's lvm.c under --tier1, compared.
# Usage: objects.sh BASE HEAD LABEL  (takes the lock itself)
set -euo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379 EXCLUSIVE_TITLE="Issue 1379: compare base and head objects" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    exec "$HOME/buster-fast-bench/exclusive.sh" timeout 200 bash "$PWD/objects.sh" locked "$@"
fi
shift
base=$1; head=$2; label=$3
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$HOME/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src
mkdir -p out/$label
for side in base head; do
    compiler=$base; [[ $side == head ]] && compiler=$head
    taskset -c 2 "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label/sqlite.o
    mv out/$label/sqlite.o out/$label/sqlite-$side.o
    taskset -c 2 "$compiler" -c -w --tier1 --lanes=1 "-I$lua" "$lua/lvm.c" -o out/$label/lua.o
    mv out/$label/lua.o out/$label/lua-$side.o
done
sha256sum out/$label/*.o
cmp out/$label/sqlite-base.o out/$label/sqlite-head.o && cmp out/$label/lua-base.o out/$label/lua-head.o && echo "objects identical"
