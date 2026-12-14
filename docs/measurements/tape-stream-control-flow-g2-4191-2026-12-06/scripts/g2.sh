#!/bin/bash
# g2.sh: buster#4191's slice 1 (control flow), G2: is the plain -c what it was? Two Release builds on the 9700X, each under the
# lock: main (BASE, fetched from GitHub) and the slice (BASE and slice.patch, the slice's changes to src/ and cmake/).
# Then, in one hold: the tape path's two units' objects compared (their disassembly with relocations), and sqlite3.c
# compiled by each build's plain -c in rotation, a warm-up of each and then ROUNDS rounds, each process under perf stat
# on CPU 2 (taskset outside perf stat, so that its exec isn't counted).
set -uo pipefail
W=$HOME/buster-fast-bench/4191-claude-n1yezt
G=$W/g2s1
R=$G/results
T=/tmp/4191-claude-n1yezt-g2s1
BASE=366566561bcb02ee34e809ce36ae76f3880ecac2
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4191-claude-n1yezt
export EXCLUSIVE_TITLE="buster#4191 (step 3 of #3817), slice 1 (control flow): G2, the plain -c before and after"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4191
LOCK=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $R $T
snapshot() { echo "== $1 $(date -Is) loadavg $(cat /proc/loadavg)"; head -1 /var/lib/buster-9700x/owner; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -8; }
for side in base head; do
    if [ ! -x $G/$side/build/compiler ]; then
        if [ ! -d $G/$side/.git ]; then
            git init -q $G/$side
            git -C $G/$side fetch -q --depth 1 https://github.com/buster14a/buster $BASE
            git -C $G/$side checkout -q --detach FETCH_HEAD
            if [ $side = head ]; then
                git -C $G/head apply --index $G/slice.patch || { echo "the patch does not apply" > $R/failed.txt; exit 1; }
            fi
        fi
        (cd $G/$side && $LOCK timeout -k 15 1500 bash -c 'head -1 /var/lib/buster-9700x/owner; ./build.sh --config Release') > $R/build-$side.log 2>&1
        echo "build exit $?" >> $R/build-$side.log
    fi
    { git -C $G/$side rev-parse HEAD; git -C $G/$side diff --cached --stat | tail -1; sha256sum $G/$side/build/compiler; ls -l $G/$side/build/compiler; } > $R/$side.tree.txt 2>&1
done
[ -x $G/base/build/compiler ] && [ -x $G/head/build/compiler ] || { echo "a build failed" > $R/failed.txt; exit 1; }
measure()
{
    snapshot before > $R/hold.log
    for unit in c_tape c_tape_g; do
        for side in base head; do
            object=$(find $G/$side/build/cmake -name "$unit.c.o" | head -1)
            echo "$side $unit $object" >> $R/objects.txt
            objdump -d -r --no-show-raw-insn "$object" | sed 1,2d > $T/$side.$unit.dis
            size -A "$object" | grep -v -E '^\.(debug|rela\.debug)' | sed 1,2d > $R/$side.$unit.size
            echo "$side $unit lines $(wc -l < $T/$side.$unit.dis) sha256 $(sha256sum < $T/$side.$unit.dis | cut -c1-64)" >> $R/objects.txt
        done
        if cmp -s $T/base.$unit.dis $T/head.$unit.dis; then echo "$unit: the same code" >> $R/objects.txt; else echo "$unit: DIFFERENT" >> $R/objects.txt; diff $T/base.$unit.dis $T/head.$unit.dis | head -200 > $R/$unit.diff; fi
    done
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
    snapshot after >> $R/hold.log
}
export -f measure snapshot
export G R T SQLITE SQFLAGS ROUNDS
rm -f $R/rounds.txt $R/objects.txt
$LOCK timeout -k 5 300 bash -c measure > $R/run.log 2>&1
echo g2-done >> $R/run.log
