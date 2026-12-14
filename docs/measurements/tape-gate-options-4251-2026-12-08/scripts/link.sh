#!/bin/bash
# One lock hold, untimed: each config's speedtest1 (the unity file by the config, its reasons logged) and Lua (the
# census's objects), linked by clang; speedtest1's --verify hash and each Lua script's output.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    mkdir -p $TS/bin $R/results/quality
    q=$R/results/quality
    : > $q/build.log
    for c in $CONFIGS; do
        echo "== $c" >> $q/build.log
        BUSTER_TEST_TAPE_BAILS=$q/speedtest1.$c.bails taskset -c 2 $(compiler_of $c) $(flags_of sqlite) -c $W/inputs/speedtest1-unity.c -o $TS/bin/speedtest1-$c.o >> $q/build.log 2>&1 || echo "speedtest1 compile FAILED $c" >> $q/build.log
        readelf -p .comment $TS/bin/speedtest1-$c.o >> $q/build.log 2>&1
        clang -o $TS/bin/speedtest1-$c $TS/bin/speedtest1-$c.o -lm >> $q/build.log 2>&1 || echo "speedtest1 link FAILED $c" >> $q/build.log
        clang -o $TS/bin/lua-$c $TS/objects/lua/$c/*.o -lm -ldl >> $q/build.log 2>&1 || echo "lua link FAILED $c" >> $q/build.log
    done
    : > $q/check.log
    for c in $CONFIGS; do
        rm -rf "${TS:?}/st" && mkdir -p $TS/st/tmp
        h=$(cd $TS/st && TMPDIR=$TS/st/tmp SQLITE_TMPDIR=$TS/st/tmp timeout 120 $TS/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $TS/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $c $h" >> $q/check.log
        for s in arithmetic calls closures strings tables; do
            out=$(cd $W/inputs && timeout 120 $TS/bin/lua-$c lua/$s.lua 2>&1 | sha256sum | cut -c1-16)
            echo "lua $s $c $out" >> $q/check.log
        done
    done
    snapshot after
}
export -f inner snapshot compiler_of flags_of
export W R T TS OPTION HEAD_COMMIT BASE_COMMIT SLICE SQLITE LUA CONFIGS
$LOCK timeout -k 15 900 bash -c inner > $R/results/link-hold.log 2>&1
