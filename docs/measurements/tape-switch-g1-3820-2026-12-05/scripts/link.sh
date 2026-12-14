#!/bin/bash
# One lock hold, untimed: each path's speedtest1 (the unity file, its reasons logged) and Lua (the compile job's
# objects), linked by clang; speedtest1's --verify hash and each Lua script's output.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    mkdir -p $T/bin $W/results/quality
    q=$W/results/quality
    : > $q/build.log
    for c in $CONFIGS; do
        echo "== $c" >> $q/build.log
        BUSTER_TEST_TAPE_BAILS=$q/speedtest1.$c.bails BUSTER_TEST_DIRECT_BAILS=$q/speedtest1.$c.bails taskset -c 2 $(compiler_of $c) $(flags_of sqlite) -c $O/inputs/speedtest1-unity.c -o $T/bin/speedtest1-$c.o >> $q/build.log 2>&1 || echo "speedtest1 compile FAILED $c" >> $q/build.log
        readelf -p .comment $T/bin/speedtest1-$c.o >> $q/build.log 2>&1
        clang -o $T/bin/speedtest1-$c $T/bin/speedtest1-$c.o -lm >> $q/build.log 2>&1 || echo "speedtest1 link FAILED $c" >> $q/build.log
        clang -o $T/bin/lua-$c $T/objects/lua/$c/*.o -lm -ldl >> $q/build.log 2>&1 || echo "lua link FAILED $c" >> $q/build.log
    done
    : > $q/check.log
    for c in $CONFIGS; do
        rm -rf "${T:?}/st" && mkdir -p $T/st/tmp
        h=$(cd $T/st && TMPDIR=$T/st/tmp SQLITE_TMPDIR=$T/st/tmp timeout 120 $T/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $T/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $c $h" >> $q/check.log
        for s in arithmetic calls closures strings tables; do
            out=$(cd $O/scripts && timeout 120 $T/bin/lua-$c lua/$s.lua 2>&1 | sha256sum | cut -c1-16)
            echo "lua $s $c $out" >> $q/check.log
        done
    done
    snapshot after
}
export -f inner snapshot compiler_of flags_of
export W T B O SQLITE LUA CONFIGS
$LOCK timeout -k 15 900 bash -c inner > $W/results/link-hold.log 2>&1
touch $W/results/link.done
