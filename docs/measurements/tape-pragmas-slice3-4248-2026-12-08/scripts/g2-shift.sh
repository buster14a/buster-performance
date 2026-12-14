#!/bin/bash
# g2-shift.sh: buster#4248, is the alias attribute commit's +1.1K instructions on sqlite3.c's plain -c the placement of
# usage: g2-shift.sh ["SHIFT..."] [RESULTS_SUFFIX]; the first run took the default shifts, the second "384 768" -2
# code it doesn't run? The merged branch's own objects (g2/merged, b98572cc) linked again with SHIFT bytes of padding
# before c_tape.c's code (build.sh shifts), then one hold: a warm-up compile by each build, ROUNDS rounds of each
# build's plain -c, the order rotated each round, each process under perf stat on CPU 2, and the objects compared.
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
R=$G/results-shift${2:-}
T=/tmp/4248-claude-1nkt0q-g2s
D=$G/shifts
SHIFTS="${1:-16 64 144 224 304}"
ROUNDS=21
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2, the merged branch's objects linked at shifted placements"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
rm -rf $R $D; mkdir -p $R $T $D
(cd $G/merged && $LOCK timeout -k 15 1500 bash -c "head -1 /var/lib/buster-9700x/owner; ./build.sh shifts --config Release $D c_tape.c $SHIFTS") > $R/build-shifts.log 2>&1
echo "shifts exit $?" >> $R/build-shifts.log
mkdir -p $T/bin
cp $G/merged/build/compiler $T/bin/merged
cp $G/final/build/compiler $T/bin/final
SIDES="merged final"
for s in $SHIFTS; do
    if [ -x $D/compiler-$s ]; then cp $D/compiler-$s $T/bin/shift$s; SIDES="$SIDES shift$s"; fi
done
{ git -C $G/merged rev-parse HEAD; git -C $G/final rev-parse HEAD; sha256sum $T/bin/*; for b in $T/bin/*; do echo "$(basename $b) $(nm $b | awk '$3 == "tape_cc_expr" {print $1}' | tr '\n' ' ')"; done; } > $R/bins.txt 2>&1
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
rm -rf $T $D
echo g2-shift-done >> $R/run.log
