#!/bin/bash
# setup.sh LABEL...: the runners, and each binary's command lists (T/bin/LABEL): `-c` one thread (LABEL.one) and
# `-c --tape-pipe` (LABEL.pipe), one compile a unit, objects relative to the run directory; sqlite3.c 10 times a
# list, the empty unit 500 times.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/lists $W/results $T
cd $W
[ -x $W/runlist ] || $LOCK gcc -O2 -o $W/runlist $O/scripts/runlist.c
[ -x $W/runjobs ] || $LOCK gcc -O2 -o $W/runjobs $W/scripts/runjobs.c
: > $W/empty.c
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
cp $O/lists/musl.units lists/musl.units
for label in "$@"; do
    for mode in one pipe; do
        cc="$T/bin/$label -c"
        [ $mode = pipe ] && cc="$cc --tape-pipe"
        for i in $(seq 1 10); do echo "$cc $(flags_of sqlite) $SQLITE/sqlite3.c -o sqlite3.o"; done > lists/sqlite.$label.$mode
        for u in $lua_units; do echo "$cc $(flags_of lua) $LUA/$u.c -o $u.o"; done > lists/lua.$label.$mode
        while read -r u; do echo "$cc $(flags_of musl) $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < lists/musl.units > lists/musl.$label.$mode
        for i in $(seq 1 500); do echo "$cc $W/empty.c -o empty.o"; done > lists/empty.$label.$mode
    done
done
wc -l lists/* | tail -1
