#!/bin/bash
# Issue 1379 (session p8stzc): flat cycles profile of five sqlite3.c --tier1 compiles, and a dwarf call-graph profile.
# Usage: profile.sh COMPILER LABEL  (takes the lock itself)
set -uo pipefail
cd "$(dirname "$0")"
if [[ "${1:-}" != locked ]]; then
    export EXCLUSIVE_OWNER=claude-1379-p8 EXCLUSIVE_TITLE="Issue 1379: verifier cycle profile" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1379
    "$HOME/buster-fast-bench/exclusive.sh" timeout 500 bash "$PWD/profile.sh" locked "$@"
    touch out/$2-profile.done
    exit
fi
shift
compiler=$1
label=$2
export SOURCE_DATE_EPOCH=1792454400
unset CPATH C_INCLUDE_PATH
sq=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p out
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } > out/$label-profile.load
taskset -c 2 perf record -q -e cycles:u -c 100003 -o out/$label-flat.data -- bash -c 'for i in 1 2 3 4 5; do "$@" || exit; done' bash "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label-flat.o
taskset -c 2 perf record -q -e cycles:u -F 3999 --call-graph dwarf,32768 -o out/$label-calls.data -- "$compiler" -c -w --tier1 --lanes=1 -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 "-I$sq" "$sq/sqlite3.c" -o out/$label-calls.o
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; } >> out/$label-profile.load
sha256sum out/$label-flat.o out/$label-calls.o > out/$label.sha256
perf report -i out/$label-flat.data --stdio --no-children --percent-limit 0 -n --show-total-period --sort symbol > out/$label-flat.report 2>/dev/null
