#!/bin/bash
# g2-parts.sh: buster#4248, which file of the alias attribute commit (1fd4ce60) moves sqlite3.c's plain -c by +1.1K
# instructions against the merged branch (b98572cc)? In the final tree, one lock hold a build: testonly (final with
# merged's c_tape_cc.c: only the test file differs from merged), cconly (final with merged's c_tape_test.c: only
# tape_cc_weak_end differs), and final again, restored (its sha256 should be the first build's). Then one hold: a warm-up
# compile by each build, ROUNDS rounds of each build's plain -c, the order rotated each round, under perf stat on CPU 2.
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
F=$G/final
R=$G/results-parts
T=/tmp/4248-claude-1nkt0q-g2p
MERGED=b98572ccb180c88cf44c10dfa3e06fec380dcf9c
FINAL=1fd4ce608d01624f512bdc46e1373d82b55a6bed
CC=src/buster/compiler/c_tape_cc.c
TEST=src/buster/compiler/c_tape_test.c
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2, the alias attribute commit's files as variants"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
rm -rf $R $T; mkdir -p $R $T/bin
[ "$(git -C $F rev-parse HEAD)" = "$FINAL" ] && [ -z "$(git -C $F status --short)" ] || { echo "the final tree isn't a clean $FINAL" > $R/failed.txt; exit 1; }
git -C $F cat-file -e $MERGED 2> /dev/null || git -C $F fetch -q https://github.com/buster14a/buster $MERGED
cp $G/merged/build/compiler $T/bin/merged
cp $F/build/compiler $T/bin/final
variant()
{
    local name=$1
    git -C $F status --short > $R/tree-$name.txt
    (cd $F && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build-$name.log 2>&1
    echo "build exit $?" >> $R/build-$name.log
    cp $F/build/compiler $T/bin/$name
}
git -C $F checkout -q $MERGED -- $CC
variant testonly
git -C $F checkout -q $FINAL -- $CC
git -C $F checkout -q $MERGED -- $TEST
variant cconly
git -C $F checkout -q $FINAL -- $TEST
variant rebuilt
git -C $F status --short > $R/tree-after.txt
sha256sum $T/bin/* > $R/bins.txt
SIDES="merged final testonly cconly rebuilt"
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
measure()
{
    snapshot before > $R/hold.log
    sleep 1
    for side in $SIDES; do
        taskset -c 2 $T/bin/$side -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
        echo "$side warm-up status $?" >> $R/hold.log
    done
    local order=$SIDES
    for i in $(seq 1 $ROUNDS); do
        for side in $order; do
            taskset -c 2 perf stat -x, -o $T/perf.csv -e instructions:u,cycles:u,cycles:k,task-clock -- $T/bin/$side -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
            echo "$i $side status $? $(grep -v '^#' $T/perf.csv | grep . | cut -d, -f1,3 | tr '\n' ' ')" >> $R/rounds.txt
        done
        order="${order#* } ${order%% *}"
    done
    sha256sum $T/*.o >> $R/objects.txt
    snapshot after >> $R/hold.log
}
export -f measure snapshot
export R T SQLITE SQFLAGS ROUNDS SIDES
$LOCK timeout -k 5 400 bash -c measure > $R/run.log 2>&1
rm -rf $T
echo g2-parts-done >> $R/run.log
