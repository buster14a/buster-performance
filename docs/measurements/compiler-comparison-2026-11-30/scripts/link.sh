#!/bin/bash
# One lock hold, untimed: each config's speedtest1 (the unity file) and Lua (the compile jobs' objects), linked by clang
# (buster's own driver where clang's link fails); speedtest1's --verify hash and each Lua script's output.
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    mkdir -p $W/bin $W/results/quality
    q=$W/results/quality
    : > $q/build.log
    for c in $CONFIGS; do
        cc=$(compiler_of $c)
        echo "== $c" >> $q/build.log
        taskset -c 2 $cc $(flags_of sqlite $c) -c $W/inputs/speedtest1-unity.c -o $W/bin/speedtest1-$c.o >> $q/build.log 2>&1 || echo "speedtest1 compile FAILED $c" >> $q/build.log
        linker=clang; ld=clang; [ $c = tcc ] && { linker=tcc; ld=/usr/bin/tcc; }
        $ld -o $W/bin/speedtest1-$c $W/bin/speedtest1-$c.o -lm >> $q/build.log 2>&1 || { linker=buster; $B -o $W/bin/speedtest1-$c $W/bin/speedtest1-$c.o -lm >> $q/build.log 2>&1; }
        echo "speedtest1 $c linker $linker" >> $q/build.log
        linker=clang; ld=clang; [ $c = tcc ] && { linker=tcc; ld=/usr/bin/tcc; }
        $ld -o $W/bin/lua-$c $W/objects/lua/$c/*.o -lm -ldl >> $q/build.log 2>&1 || { linker=buster; $B -o $W/bin/lua-$c $W/objects/lua/$c/*.o -lm -ldl >> $q/build.log 2>&1; }
        echo "lua $c linker $linker" >> $q/build.log
    done
    : > $q/check.log
    for c in $CONFIGS; do
        rm -rf $T/st && mkdir -p $T/st/tmp
        h=$(cd $T/st && TMPDIR=$T/st/tmp SQLITE_TMPDIR=$T/st/tmp timeout 120 $W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $T/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $c $h" >> $q/check.log
        for s in arithmetic calls closures strings tables; do
            out=$(cd $W/scripts && timeout 120 $W/bin/lua-$c lua/$s.lua 2>&1 | sha256sum | cut -c1-16)
            echo "lua $s $c $out" >> $q/check.log
        done
    done
    snapshot after
}
export -f inner snapshot compiler_of flags_of
export W T B SQLITE LUA MUSL MUSLGEN CONFIGS
$LOCK timeout -k 15 1200 bash -c inner > $W/results/link-hold.log 2>&1
touch $W/results/link.done
