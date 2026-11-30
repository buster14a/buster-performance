#!/bin/bash
# quality.sh: speedtest1 (the comparison record's unity file and options) built by each configuration, linked by
# clang, verified, then 11 rounds of every build in rotation on CPU 2, one lock hold for the builds and one for the
# rounds.
set -uo pipefail
. "$(dirname "$0")/common.sh"
CONFIGS="tape direct tier0 tier0-no-inline tier1 tier1-no-inline"
words_of()
{
    case $1 in
        tape) echo $B --tape ;;
        direct) echo $B ;;
        tier0) echo $B --no-direct ;;
        tier0-no-inline) echo $B --no-direct --tier0-no-inline ;;
        tier1) echo $B --tier1 ;;
        tier1-no-inline) echo $B --tier1 --tier1-no-inline ;;
    esac
}
build()
{
    snapshot before
    for c in $CONFIGS; do
        taskset -c 2 $(words_of $c) $SQFLAGS -I$INPUTS -c $INPUTS/speedtest1-unity.c -o $D/bin/speedtest1-$c.o || echo "compile FAILED $c"
        readelf -p .comment $D/bin/speedtest1-$c.o | tail -2
        /usr/bin/clang -o $D/bin/speedtest1-$c $D/bin/speedtest1-$c.o -lm || echo "link FAILED $c"
        rm -rf $T/st && mkdir -p $T/st/tmp
        h=$(cd $T/st && TMPDIR=$T/st/tmp SQLITE_TMPDIR=$T/st/tmp timeout 120 $D/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $T/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $c $h"
        size $D/bin/speedtest1-$c.o | tail -1
    done
    snapshot after
}
rounds()
{
    snapshot before
    set -- $CONFIGS
    n=$#
    configs=("$@")
    for r in $(seq 0 11); do
        for k in $(seq 0 $((n - 1))); do
            c=${configs[$(((r + k) % n))]}
            f=$out/$c.$r
            rm -rf $T/rt && mkdir -p $T/rt/tmp
            echo "$D/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $T/rt/db" > $out/cmd
            (cd $T/rt && TMPDIR=$T/rt/tmp SQLITE_TMPDIR=$T/rt/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $RUNLIST $out/cmd > $f.wall 2>/dev/null)
        done
    done
    snapshot after
}
export -f build rounds words_of snapshot
out=$D/results/quality
mkdir -p $out $D/bin $T
export D T B SQLITE SQFLAGS INPUTS RUNLIST CONFIGS out
$LOCK timeout -k 15 600 bash -c build > $out/build.log 2>&1
$LOCK timeout -k 15 900 bash -c rounds > $out/hold.log 2>&1
echo quality-done
