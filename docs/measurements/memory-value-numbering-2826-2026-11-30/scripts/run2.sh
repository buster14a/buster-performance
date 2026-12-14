#!/bin/bash
# Build the second experiment tree, then measure compile cost by variant. Each step its own lock hold.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: what the pass costs the compile, by part (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
H=3c81242b768e3f2a17ae180aee1c2600aff2b26b
cd $D
if [ ! -d src2 ]; then git clone -q src src2 && (cd src2 && git checkout -q $H); fi
(cd src2 && git checkout -q -- . && git apply ../exp-policy4.patch && git status --short) || { echo "patch failed"; exit 1; }
cd src2
$X timeout 1200 ./build.sh --config Release > $D/build2.log 2>&1 || { echo "build failed"; exit 1; }
./build/compiler --version > /dev/null || { echo "no compiler"; exit 1; }
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
mkdir -p $D/compile
for k in 1 2; do
$X timeout 500 bash -c "(cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6) > $D/compile/st-$k.before; taskset -c 2 $D/src2/build/compiler measure-compile --runs 5 --variant --tier1-memory-policy=16 --variant --tier1-memory-policy=0 --variant --tier1-memory-policy=64 -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c > $D/compile/st-$k.txt 2>&1" || { echo "measure st $k failed"; exit 1; }
done
$X timeout 300 bash -c "cd $D/compile && for p in 96 112; do BUSTER_MEMORY_POLICY=\$p taskset -c 2 $D/src2/build/compiler --tier1 --tier1-passes=+memory --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c -o x.o 2>&1 | grep memory- > phases-\$p.txt; done" || { echo "phases failed"; exit 1; }
$X timeout 300 bash -c "taskset -c 2 $D/src2/build/compiler measure-compile --runs 7 --variant --tier1-memory-policy=16 --variant --tier1-memory-policy=0 --variant --tier1-memory-policy=64 -- --tier1 --lanes 1 -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -c $D/inputs/lua-5.4.8/src/lvm.c > $D/compile/lvm.txt 2>&1" || { echo "measure lvm failed"; exit 1; }
echo "run2 done"
