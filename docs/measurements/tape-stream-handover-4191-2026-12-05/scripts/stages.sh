#!/bin/bash
# stages.sh: where a compile's time goes by stage, for each configuration, one lock hold a configuration.
#   sqlite3.c: a warm-up, 11 whole processes under perf stat, then 7 runs with --time-stages.
#   Lua's 33 units: a warm-up of each, then 5 runs of each with --time-stages.
# One-lane configurations (NAME-1) are pinned to CPU 2 with --lanes 1; the others (NAME-n) take the lanes the driver
# gives them. The tape path has no lanes.
set -uo pipefail
. "$(dirname "$0")/common.sh"
sqlite_one()
{
    name=$1; pin=$2; shift 2
    out=$R/stages/sqlite/$name
    mkdir -p $out
    snapshot before > $out/hold.log
    echo "$pin $* -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o" > $out/command.txt
    $pin "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > /dev/null 2>&1
    echo "warm-up status $?" >> $out/hold.log
    perf stat -x, -o $out/perf.csv -e task-clock,cycles:u,instructions:u,cycles:k -r 11 -- $pin "$@" -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > $out/stdout.txt 2> $out/stderr.txt
    echo "perf status $?" >> $out/hold.log
    for i in 1 2 3 4 5 6 7; do
        $pin "$@" --time-stages -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$name.o > $out/stages.$i.txt 2>&1
        echo "stages.$i status $?" >> $out/hold.log
    done
    readelf -p .comment $T/$name.o > $out/comment.txt 2>&1
    ls -l $T/$name.o >> $out/comment.txt
    snapshot after >> $out/hold.log
}
lua_one()
{
    name=$1; pin=$2; shift 2
    out=$R/stages/lua/$name
    mkdir -p $out $T/lua-$name
    snapshot before > $out/hold.log
    echo "$pin $* $LUAFLAGS -c $LUA/UNIT.c -o $T/lua-$name/UNIT.o" > $out/command.txt
    for u in $LUAUNITS; do
        $pin "$@" $LUAFLAGS -c $LUA/$u.c -o $T/lua-$name/$u.o > /dev/null 2>&1
        echo "$u warm-up status $?" >> $out/hold.log
    done
    for i in 1 2 3 4 5; do
        for u in $LUAUNITS; do
            $pin "$@" --time-stages $LUAFLAGS -c $LUA/$u.c -o $T/lua-$name/$u.o > $out/$u.$i.txt 2>&1 || echo "$u run $i FAILED" >> $out/hold.log
        done
    done
    snapshot after >> $out/hold.log
}
export -f sqlite_one lua_one snapshot
export R T B SQLITE SQFLAGS LUA LUAFLAGS LUAUNITS
mkdir -p $T
$LOCK timeout -k 5 120 bash -c "sqlite_one tape 'taskset -c 2' $(words_of tape)"
$LOCK timeout -k 5 300 bash -c "sqlite_one tier0-1 'taskset -c 2' $(words_of tier0) --lanes 1"
$LOCK timeout -k 5 600 bash -c "sqlite_one tier1-1 'taskset -c 2' $(words_of tier1) --lanes 1"
$LOCK timeout -k 5 600 bash -c "sqlite_one tier1-nolife-1 'taskset -c 2' $(words_of tier1-nolife) --lanes 1"
$LOCK timeout -k 5 300 bash -c "sqlite_one tier0-n '' $(words_of tier0)"
$LOCK timeout -k 5 600 bash -c "sqlite_one tier1-n '' $(words_of tier1)"
$LOCK timeout -k 5 600 bash -c "sqlite_one tier1-nolife-n '' $(words_of tier1-nolife)"
$LOCK timeout -k 5 300 bash -c "lua_one tape 'taskset -c 2' $(words_of tape)"
$LOCK timeout -k 5 300 bash -c "lua_one tier0-1 'taskset -c 2' $(words_of tier0) --lanes 1"
$LOCK timeout -k 5 600 bash -c "lua_one tier1-1 'taskset -c 2' $(words_of tier1) --lanes 1"
$LOCK timeout -k 5 600 bash -c "lua_one tier1-nolife-1 'taskset -c 2' $(words_of tier1-nolife) --lanes 1"
echo stages-done
