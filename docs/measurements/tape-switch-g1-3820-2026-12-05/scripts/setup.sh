#!/bin/bash
# The tree at COMMIT and its Release build (one lock hold), the runner, and the command lists: one compile a unit,
# objects relative to the run directory; the empty unit 500 times a round.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/lists $W/results $T
cd $W
$LOCK gcc -O2 -o $W/runlist $O/scripts/runlist.c
if [ ! -d $T/tree ]; then git init -q $T/tree; fi
git -C $T/tree fetch -q --depth 1 https://github.com/buster14a/buster $COMMIT
git -C $T/tree checkout -q --detach $COMMIT
git -C $T/tree rev-parse HEAD > results/buster.commit
(cd $T/tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.log 2>&1
: > $W/empty.c
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
cp $O/lists/musl.units lists/musl.units
for c in $CONFIGS; do
    cc=$(compiler_of $c)
    echo "$cc $(flags_of sqlite) -c $SQLITE/sqlite3.c -o sqlite3.o" > lists/sqlite.$c
    for u in $lua_units; do echo "$cc $(flags_of lua) -c $LUA/$u.c -o $u.o"; done > lists/lua.$c
    while read -r u; do echo "$cc $(flags_of musl) -c $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < lists/musl.units > lists/musl.$c
    for i in $(seq 1 500); do echo "$cc -c $W/empty.c -o empty.o"; done > lists/empty.$c
done
wc -l lists/* | tail -1
echo setup-done
