#!/bin/bash
# compile.sh: sqlite3.c's -c by each path, one lock hold a configuration: 11 whole processes under perf stat (after
# one warm-up), then 5 runs with --time-stages. One-lane configurations are pinned to CPU 2; the others take the
# lanes the driver gives them.
set -uo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $T $D/results/compile
one()
{
    name=$1; pin=$2; shift 2
    out=$D/results/compile/$name
    mkdir -p $out
    snapshot before > $out/hold.log
    $pin "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > /dev/null 2>&1
    perf stat -x, -o $out/perf.csv -e task-clock,cycles:u,instructions:u,cycles:k -r 11 -- $pin "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > $out/stdout.txt 2> $out/stderr.txt
    perf stat -o $out/perf.txt -e task-clock,cycles:u,instructions:u,cycles:k -r 11 -- $pin "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > /dev/null 2>&1
    for i in 1 2 3 4 5; do
        $pin "$@" --time-stages -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > $out/stages.$i.txt 2>&1
    done
    readelf -p .comment $T/$name.o > $out/comment.txt 2>&1
    ls -l $T/$name.o >> $out/comment.txt
    snapshot after >> $out/hold.log
}
export -f one snapshot
export D T B SQLITE SQFLAGS
$LOCK timeout -k 5 120 bash -c "one tape 'taskset -c 2' $B --tape"
$LOCK timeout -k 5 120 bash -c "one direct 'taskset -c 2' $B"
$LOCK timeout -k 5 300 bash -c "one tier0-1 'taskset -c 2' $B --no-direct --lanes 1"
$LOCK timeout -k 5 300 bash -c "one tier0-n '' $B --no-direct"
$LOCK timeout -k 5 600 bash -c "one tier1-1 'taskset -c 2' $B --tier1 --lanes 1"
$LOCK timeout -k 5 600 bash -c "one tier1-n '' $B --tier1"
echo compile-done
