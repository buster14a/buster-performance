#!/bin/bash
# quality.sh: what the lifetimes buy Tier 1's code. speedtest1 (compiler-comparison-2026-11-30's unity file and
# options) built with --tier1 and with --tier1 --tier1-no-lifetimes, linked by clang, verified, then 11 rounds of
# each in rotation on CPU 2 after a warm-up round 0: one lock hold for the builds and one for the rounds.
set -uo pipefail
. "$(dirname "$0")/common.sh"
CONFIGS="tier1 tier1-nolife"
build()
{
    snapshot before
    for c in $CONFIGS; do
        taskset -c 2 $(words_of $c) $SQFLAGS -I$INPUTS -c $INPUTS/speedtest1-unity.c -o $W/bin/speedtest1-$c.o || echo "compile FAILED $c"
        readelf -p .comment $W/bin/speedtest1-$c.o | tail -2
        /usr/bin/clang -o $W/bin/speedtest1-$c $W/bin/speedtest1-$c.o -lm || echo "link FAILED $c"
        rm -rf $T/st && mkdir -p $T/st/tmp
        h=$(cd $T/st && TMPDIR=$T/st/tmp SQLITE_TMPDIR=$T/st/tmp timeout 120 $W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 --verify $T/st/db 2>&1 | grep -i 'verification hash')
        echo "speedtest1 $c $h"
        size $W/bin/speedtest1-$c.o | tail -1
        sha256sum $W/bin/speedtest1-$c.o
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
            echo "$W/bin/speedtest1-$c --shrink-memory --reprepare --stats --journal wal --size 5 --heap 40000000 64 --testset mix1 $T/rt/db" > $out/cmd
            (cd $T/rt && TMPDIR=$T/rt/tmp SQLITE_TMPDIR=$T/rt/tmp perf stat -x, -o $f.perf -e task-clock,cycles:u,instructions:u -- taskset -c 2 $RUNLIST $out/cmd > $f.wall 2>/dev/null)
            echo "$c round $r status $?"
        done
    done
    snapshot after
}
export -f build rounds words_of snapshot
out=$R/quality
mkdir -p $out $W/bin $T
export W T B R SQLITE SQFLAGS INPUTS RUNLIST CONFIGS out
$LOCK timeout -k 15 600 bash -c build > $out/build.log 2>&1
$LOCK timeout -k 15 900 bash -c rounds > $out/hold.log 2>&1
echo quality-done
