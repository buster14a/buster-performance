#!/bin/bash
# exp.sh NAME FROM_COMMIT_DIR < patch.b64: a copy of a built tree with the patch, its Release build, and G2's count.
set -uo pipefail
NAME=$1 FROM=$2
W=$HOME/buster-fast-bench/4251-gate-claude
T=/tmp/4251-gate-claude
export EXCLUSIVE_OWNER=4251-gate-claude EXCLUSIVE_TITLE="buster#4251: G2 experiments (the plain -c sqlite3.c)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4251
LOCK=$HOME/buster-fast-bench/exclusive.sh
CORPUS=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
E=$T/exp-$NAME
rm -rf $E; cp -a $(ls -d $T/$FROM*/ | head -1) $E; rm -rf $E/build
base64 -d > $E.patch
if [ -s $E.patch ]; then git -C $E apply --whitespace=nowarn $E.patch || { echo apply-failed; exit 1; }; fi
(cd $E && BUSTER_DEBUG_INFO=0 $LOCK timeout -k 15 1200 ./build.sh --config Release) > $E.build.log 2>&1 || { echo build-failed; tail -20 $E.build.log; exit 1; }
cmd="$E/build/compiler -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$CORPUS/sqlite -I$W/inputs -c $CORPUS/sqlite/sqlite3.c -o $E.o"
$LOCK bash -c "for i in \$(seq 0 11); do perf stat -x, -e instructions:u -- taskset -c 2 $cmd 2>&1 >/dev/null | grep instructions; done" > $E.counts 2>&1
echo "$NAME $(tail -11 $E.counts | cut -d, -f1 | sort -n | sed -n 6p)"
rm -rf "${E:?}" $E.o
