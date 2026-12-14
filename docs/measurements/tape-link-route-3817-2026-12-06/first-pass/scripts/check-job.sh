#!/bin/bash
# One lock hold, untimed: hello, Lua, SQLite's shell and speedtest1 as each build's command links them (base: the
# full pipeline's units and link; head: the tape path's units and the foreign objects' link of them), then run; their
# outputs must be the same. Each line: program, what ran, build, and a hash of its output (or the output).
set -uo pipefail
. "$(dirname "$0")/common.sh"
inner()
{
    snapshot before
    q=$W/results/check
    mkdir -p $q $T/bin
    : > $q/check.log
    for k in base head; do
        for p in hello lua shell speedtest1; do
            mkdir -p $T/build/$p-$k
            ( cd $T/build/$p-$k && rm -f $q/$p.$k.bails && BUSTER_TEST_TAPE_BAILS=$q/$p.$k.bails $W/compiler-$k $(program_flags $p) $(program_sources $p) $(program_libs $p) -o $T/bin/$p-$k > $q/$p.$k.stderr 2>&1
              echo "$p $k build status $?; left $(cat $q/$p.$k.bails 2>/dev/null | grep -vc 'a link of the path'); links again $(cat $q/$p.$k.bails 2>/dev/null | grep -c 'a link of the path'); $(file -b $T/bin/$p-$k | cut -d, -f1-2,4-5)" >> $q/check.log )
        done
        echo "hello $k $($T/bin/hello-$k 2>&1 | sha256sum | cut -c1-16) status $?" >> $q/check.log
        for s in arithmetic calls closures strings tables; do
            echo "lua $s $k $(cd $O/scripts && timeout 120 $T/bin/lua-$k lua/$s.lua 2>&1 | sha256sum | cut -c1-16)" >> $q/check.log
        done
        echo "shell $k $(timeout 60 $T/bin/shell-$k :memory: 'create table t(a,b); insert into t values(1,2.5),(3,sqrt(16)); select sum(a*b), sqlite_version(), group_concat(a) from t;' 2>&1)" >> $q/check.log
        rm -rf "${T:?}/st" && mkdir -p $T/st/tmp
        echo "speedtest1 $k $(cd $T/st && TMPDIR=$T/st/tmp SQLITE_TMPDIR=$T/st/tmp timeout 120 $T/bin/speedtest1-$k --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $T/st/db 2>&1 | grep -i 'verification hash')" >> $q/check.log
    done
    snapshot after
}
export -f inner snapshot program_sources program_flags program_libs
export W T O F SQLITE LUA SQLITE_FLAGS SHELL_FLAGS LUA_FLAGS LUA_UNITS
$LOCK timeout -k 15 540 bash -c inner > $W/results/check-hold.log 2>&1
touch $W/results/check.done
