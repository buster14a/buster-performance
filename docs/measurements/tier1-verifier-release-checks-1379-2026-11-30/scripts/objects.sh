#!/bin/bash
# Issue 1379 (session p8stzc): the objects a compiler writes for sqlite3.c and lvm.c (--tier1, one lane), and their hashes.
# Usage: objects.sh COMPILER LABEL  (takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: objects of a candidate" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    "$HOME/buster-fast-bench/exclusive.sh" timeout 300 bash "$PWD/objects.sh" locked "$@"
    touch out/$2-objects.done
    exit
fi
shift
compiler=$1; label=$2
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
lua=$HOME/buster-fast-bench/3309-claude/inputs/lua-5.4.8/src
mkdir -p out
taskset -c 2 "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label-sqlite.o
taskset -c 2 "$compiler" -c -w --tier1 --lanes=1 "-I$lua" "$lua/lvm.c" -o out/$label-lua.o
sha256sum out/$label-sqlite.o out/$label-lua.o > out/$label-objects.sha256
