#!/bin/bash
# One lock hold, untimed: each program as today's command links it, and linked from tape's objects and from the full
# pipeline's through the foreign-object path, run; their outputs must be the same.
set -uo pipefail
. "$(dirname "$0")/common.sh"
. "$(dirname "$0")/programs.sh"
inner()
{
    snapshot before
    q=$W/results/check
    mkdir -p $q
    : > $q/check.log
    for k in today ltape lfull; do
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
export -f inner snapshot
export W T O
$LOCK timeout -k 15 540 bash -c inner > $W/results/check-hold.log 2>&1
touch $W/results/check.done
