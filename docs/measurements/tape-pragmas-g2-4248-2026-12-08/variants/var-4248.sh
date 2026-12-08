#!/bin/bash
# var-4248.sh: buster#4248's G2 parts. Variants of the branch's head built on the 9700X (one lock hold a build), then
# one hold: ROUNDS rounds of sqlite3.c's plain -c by each binary, in a rotating order, under perf stat on CPU 2.
# usage: var-4248.sh NAME:COMMIT[:REVERT_COMMIT:FILE,FILE...|:patch:PATCH_FILE] ...   (the base and head builds of g2-4248.sh join as base, head)
set -uo pipefail
unset SOURCE_DATE_EPOCH BUSTER_NO_TAPE BUSTER_TEST_TAPE_BAILS
W=$HOME/buster-fast-bench/4248-claude-1nkt0q
G=$W/g2
V=$G/var
B=$G/bins
R=$G/var-results/$(date +%Y%m%dT%H%M%S)
T=/tmp/4248-claude-1nkt0q-var
ROUNDS=${ROUNDS:-11}
SQLITE=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
SQFLAGS="-DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$SQLITE"
export EXCLUSIVE_OWNER=4248-claude-1nkt0q
export EXCLUSIVE_TITLE="buster#4248 (tape parity, pragmas): G2's parts, sqlite3.c's plain -c by variants of the branch"
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4248
LOCK=$HOME/buster-fast-bench/exclusive.sh
mkdir -p $R $T $B
[ -d $V/.git ] || git init -q $V
names="base head"
ln -sf $G/base/build/compiler $B/base
ln -sf $G/head/build/compiler $B/head
for spec in "$@"; do
    IFS=: read -r name commit revert files <<< "$spec"
    names="$names $name"
    [ -x $B/$name ] && [ ! -L $B/$name ] && continue
    git -C $V fetch -q --depth 1 https://github.com/buster14a/buster $commit || { echo "fetch $commit failed" >> $R/failed.txt; exit 1; }
    git -C $V checkout -q -f --detach $commit
    if [ "${revert:-}" = patch ]; then
        git -C $V apply $W/$files || { echo "patch $files failed" >> $R/failed.txt; exit 1; }
    elif [ -n "${revert:-}" ]; then
        git -C $V fetch -q --depth 1 https://github.com/buster14a/buster $revert
        git -C $V checkout -q $revert -- $(echo $files | tr ',' ' ')
    fi
    git -C $V status --short > $R/tree-$name.txt
    (cd $V && $LOCK timeout -k 15 1500 bash -c './build.sh --config Release') > $R/build-$name.log 2>&1
    echo "build exit $?" >> $R/build-$name.log
    rm -f $B/$name; cp $V/build/compiler $B/$name || { echo "build $name failed" >> $R/failed.txt; exit 1; }
done
sha256sum $(for n in $names; do readlink -f $B/$n; done) > $R/binaries.txt 2>&1
measure()
{
    echo "== before $(date -Is) loadavg $(cat /proc/loadavg)" > $R/hold.log
    sleep 1
    for n in $names; do taskset -c 2 $B/$n -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$n.o > /dev/null 2>&1; echo "$n warm-up $?" >> $R/hold.log; done
    set -- $names
    for i in $(seq 1 $ROUNDS); do
        for n in "$@"; do
            taskset -c 2 perf stat -x, -o $T/perf.csv -e instructions:u,cycles:u,task-clock -- $B/$n -c $SQFLAGS $SQLITE/sqlite3.c -o $T/$n.o > /dev/null 2>&1
            echo "$i $n status $? $(grep -v '^#' $T/perf.csv | grep . | cut -d, -f1,3 | tr '\n' ' ')" >> $R/rounds.txt
        done
        first=$1; shift; set -- "$@" $first
    done
    sha256sum $T/*.o >> $R/objects.txt
    echo "== after $(date -Is) loadavg $(cat /proc/loadavg)" >> $R/hold.log
}
export -f measure
export R T B SQLITE SQFLAGS ROUNDS names
$LOCK timeout -k 5 300 bash -c measure > $R/run.log 2>&1
awk '{split($5,a,","); s[$2]+=a[1]; c[$2]+=1; if (!($2 in mn) || a[1]<mn[$2]) mn[$2]=a[1]; if (a[1]>mx[$2]) mx[$2]=a[1]} END {for (n in s) printf "%s mean %.0f min %d max %d\n", n, s[n]/c[n], mn[n], mx[n]}' $R/rounds.txt | sort > $R/summary.txt
echo var-done $R >> $R/run.log
echo $R > $G/var-latest
