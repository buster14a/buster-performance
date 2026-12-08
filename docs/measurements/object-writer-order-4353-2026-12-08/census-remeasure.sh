#!/bin/sh
S=/tmp/claude-1000/s/014072117915/scratchpad
export CORES_TITLE="#4353 census re-measure"
export CORES_LINK="https://github.com/buster14a/buster/pull/4486"
LUA=/home/david/buster-lab/inputs/lua-5.4.8/src
Q=/home/david/buster-lab/inputs/sqlite-amalgamation-3530400
mkdir -p "$S/census-out"
for t in base-census after-census; do
    cd "$S/$t" || exit 1
    cores -n 2 -- ./build.sh --config Release > "$S/results/$t-build.log" 2>&1
    echo "$t build exit $?"
done
LU="$(ls "$LUA"/*.c | grep -v '/luac.c$' | tr '\n' ' ')"
SQ="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -I$Q $Q/sqlite3.c $Q/shell.c"
for t in base-census after-census; do
    C="$S/$t/build/compiler"
    export BUSTER_IMPORT_CENSUS="$S/census-out/$t-lua-static-g.bin"
    cores -n 1 -- "$C" -g -static $LU -lm -o "$S/census-out/$t-lua" > "$S/results/$t-lua.log" 2>&1
    echo "$t lua link exit $?"
    export BUSTER_IMPORT_CENSUS="$S/census-out/$t-sqlite-static-g.bin"
    cores -n 1 -- "$C" -g -static $SQ -lm -o "$S/census-out/$t-sqlite" > "$S/results/$t-sqlite.log" 2>&1
    echo "$t sqlite link exit $?"
done
echo "census done"
