#!/bin/bash
# Build the experiment, then the pass's phases by variant and the compile's cycles by variant.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: a leaner pass's phases and compile cost (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
cd $D
(cd src3 && git checkout -q -- . && git apply ../exp-policy6.patch) || { echo "patch failed"; exit 1; }
cd src3
$X timeout 1200 ./build.sh --config Release > $D/build6.log 2>&1 || { echo "build failed"; exit 1; }
./build/compiler --version > /dev/null || { echo "no compiler"; exit 1; }
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
C=$D/src3/build/compiler
mkdir -p $D/run6 && cd $D/run6
ARGS="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c"
$X timeout 300 bash -c "cd $D/run6; for r in 1 2 3; do for p in 32 1056 17440; do BUSTER_MEMORY_REPORT=$D/run6/rep-\$p-\$r.txt taskset -c 2 $C --tier1-memory-policy=\$p $ARGS -o x.o || exit 1; done; done" || { echo "phases failed"; exit 1; }
for k in 1 2; do
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > $D/run6/st-$k.before; taskset -c 2 $C measure-compile --runs 5 --variant --tier1-memory-policy=0 --variant --tier1-memory-policy=1024 --variant --tier1-memory-policy=17408 -- $ARGS > $D/run6/st-$k.txt 2>&1" || { echo "measure $k failed"; exit 1; }
done
echo "run6 done"
