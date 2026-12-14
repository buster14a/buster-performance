#!/bin/bash
# Inputs (by hash), the runner, the two trees (each build its own lock hold) and the command lists.
set -euo pipefail
. "$(dirname "$0")/common.sh"
mkdir -p $W/inputs/lua $R/lists $R/results $T
cd $W
cp $HOME/buster-fast-bench/3908-codex/inputs/st/speedtest1.c inputs/
cp $HOME/buster-fast-bench/overnight-6b10a339-20261203/case-groups/lua-5.4.8.tar.gz inputs/
cp $HOME/buster-fast-bench/3908-codex/inputs/lua/*.lua inputs/lua/
printf '%s  %s\n' b5eaf4bbcbb320fd8eb3f3e6c4cd5f51a64dd0cd70efe969634d1785e3419675 inputs/speedtest1.c \
    4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae inputs/lua-5.4.8.tar.gz \
    0a409f1633283fa31a9126b11fbfd64a1991c5d30defad07e5745d4667f5e23d $SQLITE/sqlite3.c \
    9f1212609c533224542e33220fce0f384d35c6a939d49b2c3f17cbad6cf9c4f4 inputs/lua/arithmetic.lua \
    a0d485c9497cf4bd0530637453e1cb75f52f9a94a913a38ee695c3cfa168aae0 inputs/lua/calls.lua \
    b111c0dd5c658b1ed06722531197f34a82c9c4627e5306745ef794b05a2139e4 inputs/lua/closures.lua \
    1be7b3a7893cc12e4ce42d18aacd1254111304d3c1fc81af3a5c1084bc8447b6 inputs/lua/strings.lua \
    6dc68175ad3d9fd7a09f181f609656c067a9767587ea81cccb38ef2be5202809 inputs/lua/tables.lua | sha256sum --check > $R/results/inputs.sha256
tar -xzf inputs/lua-5.4.8.tar.gz -C inputs
printf '#include "sqlite3.c"\n#define randomFunc speedtest1_randomFunc\n#include "speedtest1.c"\n' > inputs/speedtest1-unity.c
: > empty.c
gcc -O2 -o runlist.new scripts/runlist.c && mv runlist.new runlist
for t in head base; do
    commit=$HEAD_COMMIT
    [ $t = base ] && commit=$BASE_COMMIT
    if [ ! -x $T/$commit/build/compiler ]; then
        rm -rf "${T:?}/$commit"
        git init -q $T/$commit
        git -C $T/$commit fetch -q --depth 1 https://github.com/buster14a/buster $commit
        git -C $T/$commit checkout -q --detach FETCH_HEAD
        (cd $T/$commit && BUSTER_DEBUG_INFO=0 $LOCK timeout -k 15 1200 ./build.sh --config Release) > $R/results/build.$t.log 2>&1
    fi
    git -C $T/$commit rev-parse HEAD > $R/results/$t.commit
    sha256sum $T/$commit/build/compiler > $R/results/$t.compiler.sha256
done
# MODE (buster#4251's input and output forms): stdout writes each object to standard output (-o -, which runlist -q
# discards), stdin reads each source from standard input (-x c -, with -iquote of its directory for its quoted
# includes); the plain command otherwise. The sqliteplain list (G2) is always plain.
mode_line() # corpus: rewrites each line of a list for MODE
{
    if [ $1 = sqliteplain ] || [ -z "${MODE:-}" ]; then cat
    elif [ $MODE = stdout ]; then sed 's/ -o [^ ]*$/ -o -/'
    else sed -E 's|^(.*) -c ([^ ]*)/([^/ ]*\.c) (-o [^ ]*)$|\1 -iquote \2 -x c -c - \4 < \2/\3|'
    fi
}
lua_units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
(cd $MUSL && ls src/*/*.c src/*/x86_64/*.c) > $R/lists/musl.units
for corpus in sqlite sqliteplain lua musl empty; do
    for c in $(configs_of $corpus); do
        cc=$(compiler_of $c)
        case $corpus in
            sqlite|sqliteplain) echo "$cc $(flags_of $corpus) -c $SQLITE/sqlite3.c -o sqlite3.o" ;;
            lua) for u in $lua_units; do echo "$cc $(flags_of lua) -c $LUA/$u.c -o $u.o"; done ;;
            musl) while read -r u; do echo "$cc $(flags_of musl) -c $MUSL/$u -o $(echo $u | tr / _ | sed 's/\.c$/.o/')"; done < $R/lists/musl.units ;;
            empty) for i in $(seq 1 500); do echo "$cc -c $W/empty.c -o empty.o"; done ;;
        esac | mode_line $corpus > $R/lists/$corpus.$c
    done
done
wc -l $R/lists/* | tail -1
echo setup-done
