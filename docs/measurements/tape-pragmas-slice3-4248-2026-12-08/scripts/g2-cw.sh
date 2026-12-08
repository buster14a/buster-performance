#!/bin/bash
# g2-cw.sh: buster#4248, G2 for the branch's __builtin_constant_p and #pragma weak clone commits and its merge of main:
# sqlite3.c's plain -c instruction count by the earlier merge base (base, f66a3e91), the branch before the two commits
# (eval, eff58f68), after them (cw), main (main, 6f306817) and the branch merged with it (merged). cw and merged come
# from a bundle on top of the pushed a38327ad (and main), main from GitHub. Each build under the lock (one hold a build), then one hold: a
# warm-up compile by each build, ROUNDS rounds of each build's plain -c, the order rotated each round, each process
# under perf stat on CPU 2 (taskset outside perf stat), and the objects compared.
# usage: g2-cw.sh CW_SHA MERGED_SHA
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
R=$G/results-cw
T=/tmp/4248-claude-1nkt0q-g2c
EVAL=eff58f68fb99f5066df5c0b80ff44a431ad5f7ad
CW=$1
MERGED=$2
MAIN=6f3068177af1433a31534b6bf546e29a71418b90
SIDES="base eval cw main merged"
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2 of the __builtin_constant_p and weak clone commits and main's merge, sqlite3.c's plain -c"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $R $T
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
[ "$(git -C $G/eval rev-parse HEAD)" = $EVAL ] && [ -x $G/eval/build/compiler ] || { echo "eval isn't built at $G/eval" > $R/failed.txt; exit 1; }
# side SHA SOURCE...: make the side's tree at SHA from the sources (fetched in order) and build it, unless it is built.
tree()
{
    local side=$1 sha=$2
    shift 2
    if [ ! -x $G/$side/build/compiler ] || [ "$(git -C $G/$side rev-parse HEAD 2>/dev/null)" != "$sha" ]; then
        rm -rf $G/$side
        git init -q $G/$side
        while [ $# -ge 2 ]; do
            case $1 in https://*) git -C $G/$side fetch -q --depth 1 $1 $2;; *) git -C $G/$side fetch -q $1 $2;; esac
            shift 2
        done
        git -C $G/$side checkout -q --detach $sha
        [ "$(git -C $G/$side rev-parse HEAD)" = "$sha" ] || { echo "$side tree isn't $sha" > $R/failed.txt; exit 1; }
        (cd $G/$side && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build-$side.log 2>&1
        echo "build exit $?" >> $R/build-$side.log
    fi
}
GH=https://github.com/buster14a/buster
PUSHED=a38327add5ca579c440b687c971479c743185a0a
tree cw $CW $GH $PUSHED $GH $MAIN $W/g2-cw.bundle claude/modest-hopper-1nkt0q
tree main $MAIN $GH $MAIN
tree merged $MERGED $GH $PUSHED $GH $MAIN $W/g2-cw.bundle claude/modest-hopper-1nkt0q
for side in $SIDES; do { git -C $G/$side rev-parse HEAD; sha256sum $G/$side/build/compiler; } > $R/$side.tree.txt 2>&1; done
for side in $SIDES; do [ -x $G/$side/build/compiler ] || { echo "the $side build failed" > $R/failed.txt; exit 1; }; done
{ uname -r; sha256sum $SQLITE/sqlite3.c; perf --version; } > $R/host.txt 2>&1
measure()
{
    snapshot before > $R/hold.log
    sleep 1
    for side in $SIDES; do
        taskset -c 2 $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
        echo "$side warm-up status $?" >> $R/hold.log
    done
    local order=$SIDES
    for i in $(seq 1 $ROUNDS); do
        for side in $order; do
            taskset -c 2 perf stat -x, -o $T/perf.csv -e instructions:u,cycles:u,cycles:k,task-clock -- $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
            echo "$i $side status $? $(grep -v '^#' $T/perf.csv | grep . | cut -d, -f1,3 | tr '\n' ' ')" >> $R/rounds.txt
        done
        order="${order#* } ${order%% *}"
    done
    sha256sum $T/base.o $T/eval.o $T/cw.o $T/main.o $T/merged.o >> $R/objects.txt
    cmp -s $T/eval.o $T/cw.o && echo "sqlite3.o: the same bytes by eval and cw" >> $R/objects.txt
    cmp -s $T/main.o $T/merged.o && echo "sqlite3.o: the same bytes by main and merged" >> $R/objects.txt
    readelf -p .comment $T/merged.o | grep -o 'buster[a-z -]*' >> $R/objects.txt
    snapshot after >> $R/hold.log
}
export -f measure snapshot
export G R T SQLITE SQFLAGS ROUNDS SIDES
rm -f $R/rounds.txt $R/objects.txt $R/failed.txt
$LOCK timeout -k 5 400 bash -c measure > $R/run.log 2>&1
echo g2-done >> $R/run.log
