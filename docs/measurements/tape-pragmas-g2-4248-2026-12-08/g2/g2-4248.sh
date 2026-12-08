#!/bin/bash
# g2-4248.sh: buster#4248 (#4243's pragmas), G2: the plain -c instruction count of sqlite3.c by main and by the branch.
# Two Release builds on the 9700X, each under the lock (one hold a build): main (BASE) and the branch (HEAD), both
# fetched from GitHub by commit. Then one hold: a warm-up compile by each build, ROUNDS rounds of sqlite3.c by each
# build's plain -c, base first in odd rounds and head first in even ones, each process under perf stat on CPU 2
# (taskset outside perf stat), and the two objects compared.
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
R=$G/results
T=/tmp/4248-claude-1nkt0q-g2
BASE=f66a3e91b7eaa486f727fb470affb929bee17b45
HEAD_COMMIT=a38327add5ca579c440b687c971479c743185a0a
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2, sqlite3.c's plain -c by main and by the branch"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
[ -d $R ] && mv $R $G/results-$(head -1 $R/head.tree.txt | cut -c1-8)
mkdir -p $R $T
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
for side in base head; do
    commit=$BASE; [ $side = head ] && commit=$HEAD_COMMIT
    if [ -d $G/$side/.git ] && [ "$(git -C $G/$side rev-parse HEAD)" != $commit ]; then
        git -C $G/$side fetch -q --depth 1 https://github.com/buster14a/buster $commit && git -C $G/$side checkout -q --detach FETCH_HEAD && rm -f $G/$side/build/compiler
    fi
    if [ ! -x $G/$side/build/compiler ]; then
        if [ ! -d $G/$side/.git ]; then
            git init -q $G/$side
            git -C $G/$side fetch -q --depth 1 https://github.com/buster14a/buster $commit
            git -C $G/$side checkout -q --detach FETCH_HEAD
        fi
        (cd $G/$side && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build-$side.log 2>&1
        echo "build exit $?" >> $R/build-$side.log
    fi
    { git -C $G/$side rev-parse HEAD; sha256sum $G/$side/build/compiler; ls -l $G/$side/build/compiler; } > $R/$side.tree.txt 2>&1
done
[ -x $G/base/build/compiler ] && [ -x $G/head/build/compiler ] || { echo "a build failed" > $R/failed.txt; exit 1; }
{ uname -r; sha256sum $SQLITE/sqlite3.c; perf --version; } > $R/host.txt 2>&1
measure()
{
    snapshot before > $R/hold.log
    sleep 1
    for side in base head; do
        taskset -c 2 $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
        echo "$side warm-up status $?" >> $R/hold.log
    done
    for i in $(seq 1 $ROUNDS); do
        if [ $((i % 2)) = 1 ]; then order="base head"; else order="head base"; fi
        for side in $order; do
            taskset -c 2 perf stat -x, -o $T/perf.csv -e instructions:u,cycles:u,cycles:k,task-clock -- $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
            echo "$i $side status $? $(grep -v '^#' $T/perf.csv | grep . | cut -d, -f1,3 | tr '\n' ' ')" >> $R/rounds.txt
        done
    done
    sha256sum $T/base.o $T/head.o >> $R/objects.txt
    cmp -s $T/base.o $T/head.o && echo "sqlite3.o: the same bytes by both builds" >> $R/objects.txt
    readelf -p .comment $T/head.o | grep -o 'buster[a-z -]*' >> $R/objects.txt
    snapshot after >> $R/hold.log
}
export -f measure snapshot
export G R T SQLITE SQFLAGS ROUNDS
rm -f $R/rounds.txt $R/objects.txt
$LOCK timeout -k 5 300 bash -c measure > $R/run.log 2>&1
echo g2-done >> $R/run.log
