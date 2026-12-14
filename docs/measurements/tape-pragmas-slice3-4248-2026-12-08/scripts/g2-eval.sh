#!/bin/bash
# g2-eval.sh: buster#4248, G2 for the branch's pack and eval_method commits: sqlite3.c's plain -c instruction count by
# main's merge base (base), the branch before the two commits (prev, a38327ad) and after them (eval, eff58f68). The
# eval tree comes from a bundle of the two commits on top of prev's. Each build under the lock (one hold a build), then
# one hold: a warm-up compile by each build, ROUNDS rounds of each build's plain -c, the order rotated each round, each
# process under perf stat on CPU 2 (taskset outside perf stat), and the objects compared.
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
R=$G/results-eval
T=/tmp/4248-claude-1nkt0q-g2e
PREV=a38327add5ca579c440b687c971479c743185a0a
EVAL=eff58f68fb99f5066df5c0b80ff44a431ad5f7ad
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2 of the pack and eval_method commits, sqlite3.c's plain -c"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $R $T
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
[ "$(git -C $G/head rev-parse HEAD)" = $PREV ] && [ -x $G/head/build/compiler ] || { echo "prev isn't built at $G/head" > $R/failed.txt; exit 1; }
if [ ! -x $G/eval/build/compiler ]; then
    rm -rf $G/eval
    git init -q $G/eval
    git -C $G/eval fetch -q --depth 1 https://github.com/buster14a/buster $PREV
    git -C $G/eval fetch -q $W/g2-eval.bundle claude/modest-hopper-1nkt0q
    git -C $G/eval checkout -q --detach FETCH_HEAD
    [ "$(git -C $G/eval rev-parse HEAD)" = $EVAL ] || { echo "eval tree isn't $EVAL" > $R/failed.txt; exit 1; }
    (cd $G/eval && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build-eval.log 2>&1
    echo "build exit $?" >> $R/build-eval.log
fi
for side in base head eval; do { git -C $G/$side rev-parse HEAD; sha256sum $G/$side/build/compiler; } > $R/$side.tree.txt 2>&1; done
[ -x $G/eval/build/compiler ] || { echo "the eval build failed" > $R/failed.txt; exit 1; }
{ uname -r; sha256sum $SQLITE/sqlite3.c; perf --version; } > $R/host.txt 2>&1
measure()
{
    snapshot before > $R/hold.log
    sleep 1
    for side in base head eval; do
        taskset -c 2 $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
        echo "$side warm-up status $?" >> $R/hold.log
    done
    for i in $(seq 1 $ROUNDS); do
        case $((i % 3)) in 1) order="base head eval";; 2) order="head eval base";; 0) order="eval base head";; esac
        for side in $order; do
            taskset -c 2 perf stat -x, -o $T/perf.csv -e instructions:u,cycles:u,cycles:k,task-clock -- $G/$side/build/compiler -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$side.o > /dev/null 2>&1
            echo "$i $side status $? $(grep -v '^#' $T/perf.csv | grep . | cut -d, -f1,3 | tr '\n' ' ')" >> $R/rounds.txt
        done
    done
    sha256sum $T/base.o $T/head.o $T/eval.o >> $R/objects.txt
    cmp -s $T/base.o $T/eval.o && echo "sqlite3.o: the same bytes by base and eval" >> $R/objects.txt
    readelf -p .comment $T/eval.o | grep -o 'buster[a-z -]*' >> $R/objects.txt
    snapshot after >> $R/hold.log
}
export -f measure snapshot
export G R T SQLITE SQFLAGS ROUNDS
rm -f $R/rounds.txt $R/objects.txt
$LOCK timeout -k 5 300 bash -c measure > $R/run.log 2>&1
echo g2-done >> $R/run.log
