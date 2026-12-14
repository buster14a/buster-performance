#!/bin/bash
# Inputs, the runner, the compiler (one lock hold for the build) and the command lists.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/inputs $W/lists $W/results $T
cd $W
cp $HOME/buster-fast-bench/2841-claude/inputs/speedtest1.c inputs/
cp $HOME/buster-fast-bench/2841-claude/inputs/lua-5.4.8.tar.gz inputs/
printf '%s  %s\n' b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675 inputs/speedtest1.c \
    4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae inputs/lua-5.4.8.tar.gz \
    0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d $SQLITE/sqlite3.c | sha256sum --check
tar -xzf inputs/lua-5.4.8.tar.gz -C inputs
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > inputs/speedtest1-unity.c
gcc -O2 -o runlist scripts/runlist.c
if [ ! -d tree ]; then git clone -q https://github.com/buster14a/buster tree; fi
git -C tree fetch -q origin main && git -C tree checkout -q --detach FETCH_HEAD
git -C tree rev-parse HEAD > results/buster.commit
(cd tree && $LOCK timeout -k 15 900 ./build.sh --config Release) > results/build.log 2>&1
$B --version > results/buster.version 2>&1 || true
{ /usr/bin/tcc -v; clang --version | head -1; gcc --version | head -1; sha256sum /usr/bin/tcc; } > results/toolchains.txt 2>&1
# Lists: one compile command per unit, objects relative to the run directory.
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
(cd $MUSL && ls src/*/*.c src/*/x86_64/*.c) > lists/musl.units
for c in $CONFIGS; do
    cc=$(compiler_of $c)
    echo "$cc $(flags_of sqlite $c) -c $SQLITE/sqlite3.c -o sqlite3.o" > lists/sqlite.$c
    for u in $lua_units; do echo "$cc $(flags_of lua $c) -c $LUA/$u.c -o $u.o"; done > lists/lua.$c
    while read -r u; do echo "$cc $(flags_of musl $c) -c $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < lists/musl.units > lists/musl.$c
done
wc -l lists/* | tail -1
echo setup-done
