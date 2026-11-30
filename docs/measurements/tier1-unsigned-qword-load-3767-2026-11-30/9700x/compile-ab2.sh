#!/bin/bash
# buster#3767: compile time of main (base) and this change (head), znver5 builds linked in a cloud container and baked
# here, in one hold of the 9700X lock, pinned to CPU 2: speedtest1's unit (sqlite3.c and speedtest1.c, as
# measure-tier1-programs builds it) and Lua 5.4.8's 33 sources, each by --tier1 --lanes 1 -c, user instructions and
# cycles by perf stat -r 5, in 3 rounds of the order base head1 head2 head2 head1 base; head1 is the first version, head2 reads the bits in the conversion branch.
set -u
cd "$(dirname "$0")"
export EXCLUSIVE_OWNER=claude-3767 EXCLUSIVE_TITLE="GitHub issue #3767" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/3767
~/buster-fast-bench/exclusive.sh bash -c '
    set -u
    for v in base head1 head2; do
        ./$v/compiler.link bake-tables $v/compiler && chmod +x $v/compiler || { echo "bake $v failed"; exit 1; }
    done
    sha256sum base/compiler.link base/compiler head1/compiler.link head1/compiler head2/compiler.link head2/compiler
    sqlite_flags="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -Iinputs/sqlite -Iinputs"
    lua_sources=""
    for s in lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua; do
        lua_sources="$lua_sources $PWD/inputs/lua-5.4.8/src/$s.c"
    done
    for v in base head1 head2; do
        mkdir -p objects/$v/lua
        ./$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables $sqlite_flags -c -o objects/$v/speedtest1.o inputs/speedtest1-unity.c || echo "compile failed"
        (cd objects/$v/lua && ../../../$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $lua_sources) || echo "compile failed"
    done
    cmp objects/base/speedtest1.o objects/head2/speedtest1.o > /dev/null && echo "speedtest1 objects identical" || echo "speedtest1 objects differ"
    same=0
    for o in objects/base/lua/*.o; do cmp -s $o objects/head2/lua/$(basename $o) && same=$((same + 1)); done
    echo "lua objects identical: $same of $(ls objects/base/lua/*.o | wc -l)"
    for round in 1 2 3; do
        for v in base head1 head2 head2 head1 base; do
            perf stat -x, -e instructions:u,cycles:u -r 5 -o stat.tmp taskset -c 2 ./$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables $sqlite_flags -c -o /tmp/3767-speedtest1.o inputs/speedtest1-unity.c
            grep -E "instructions|cycles" stat.tmp | sed "s/^/speedtest1,$round,$v,/"
            (cd objects/$v/lua && perf stat -x, -e instructions:u,cycles:u -r 5 -o ../../../stat.tmp taskset -c 2 ../../../$v/compiler --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $lua_sources)
            grep -E "instructions|cycles" stat.tmp | sed "s/^/lua,$round,$v,/"
        done
    done
    rm -f stat.tmp /tmp/3767-speedtest1.o
' > compile-ab2.log 2>&1
echo "done $?" >> compile-ab2.log
