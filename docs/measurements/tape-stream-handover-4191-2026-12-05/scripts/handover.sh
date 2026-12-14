#!/bin/bash
# handover.sh: what leaves a unit besides its functions' code, untimed, one lock hold a corpus. Each unit of sqlite3.c
# and Lua is compiled by the tape path (its reasons for leaving logged), by the full pipeline with Tier 0 and with
# Tier 1 (--tier1-report), and each object is read by readelf: its sections, symbols and relocations. The units'
# attributes are counted in the full pipeline's -E output.
set -uo pipefail
. "$(dirname "$0")/common.sh"
unit()  # corpus unit source flags...
{
    corpus=$1; u=$2; source=$3; shift 3
    out=$R/handover/$corpus
    obj=$W/objects/$corpus
    mkdir -p $out $obj
    for c in tape tier0 tier1; do
        rm -f $out/$u.$c.bails
        BUSTER_TEST_TAPE_BAILS=$out/$u.$c.bails $(words_of $c) $([ $c = tier1 ] && echo --tier1-report) "$@" -c $source -o $obj/$u.$c.o > $out/$u.$c.stderr 2>&1
        echo "$corpus $u $c status $?"
        readelf -SW $obj/$u.$c.o > $out/$u.$c.sections 2>&1
        readelf -sW $obj/$u.$c.o > $out/$u.$c.symbols 2>&1
        readelf -rW $obj/$u.$c.o 2>&1 | gzip -9 > $out/$u.$c.relocations.gz
        readelf -p .comment $obj/$u.$c.o 2>&1 | grep -a buster > $out/$u.$c.comment
        size -A $obj/$u.$c.o > $out/$u.$c.size 2>&1
    done
    $B "$@" -E $source -o $T/$u.i 2> /dev/null
    echo "$corpus $u -E status $? bytes $(stat -c %s $T/$u.i)"
    grep -o -E '__attribute__ *\(\([^()]*(\([^()]*\))?[^()]*\)\)|_Noreturn|\binline\b|__inline__?\b|\bstatic\b|\bextern\b|_Thread_local|__thread\b|\bregister\b|\bvolatile\b|__asm__ *\(|\basm *\(' $T/$u.i | sed -E 's/ +/ /g' | sort | uniq -c | sort -rn > $out/$u.attributes
    rm -f $T/$u.i
}
sqlite()
{
    snapshot before
    unit sqlite sqlite3 $SQLITE/sqlite3.c $SQFLAGS
    unit sqlite speedtest1-unity $INPUTS/speedtest1-unity.c $SQFLAGS -I$INPUTS
    snapshot after
}
lua()
{
    snapshot before
    for u in $LUAUNITS; do unit lua $u $LUA/$u.c $LUAFLAGS; done
    snapshot after
}
export -f unit sqlite lua snapshot words_of
export R T W B SQLITE SQFLAGS INPUTS LUA LUAFLAGS LUAUNITS
mkdir -p $T $R/handover
$LOCK timeout -k 15 600 bash -c sqlite > $R/handover/sqlite.hold.log 2>&1
$LOCK timeout -k 15 600 bash -c lua > $R/handover/lua.hold.log 2>&1
echo handover-done
