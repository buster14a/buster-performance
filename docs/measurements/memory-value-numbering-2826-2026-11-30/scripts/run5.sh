#!/bin/bash
# Build the lean experiment and profile the lean pass: cycles, branch misses and L1 data misses by line.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: profile of a leaner pass (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
H=3c81242b768e3f2a17ae180aee1c2600aff2b26b
cd $D
if [ ! -d src3 ]; then git clone -q src src3 && (cd src3 && git checkout -q $H); fi
(cd src3 && git checkout -q -- . && git apply ../exp-policy5.patch) || { echo "patch failed"; exit 1; }
cd src3
$X timeout 1200 ./build.sh --config Release > $D/build3.log 2>&1 || { echo "build failed"; exit 1; }
./build/compiler --version > /dev/null || { echo "no compiler"; exit 1; }
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
C=$D/src3/build/compiler
mkdir -p $D/perf5 && cd $D/perf5
cat > inner.sh <<EOI
#!/bin/bash
set -e
cd $D/perf5
ARGS="--tier1 --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c -o x.o"
for p in 1056 32; do
  BUSTER_MEMORY_REPORT=$D/perf5/rep-\$p.txt taskset -c 2 $C --tier1-memory-policy=\$p \$ARGS
done
perf record -q -e cycles:u -c 100003 -o cyc.data -- taskset -c 2 $C --tier1-memory-policy=1024 \$ARGS
perf record -q -e branch-misses:u -c 10007 -o br.data -- taskset -c 2 $C --tier1-memory-policy=1024 \$ARGS
perf record -q -e ls_dmnd_fills_from_sys.all:u -c 10007 -o l1.data -- taskset -c 2 $C --tier1-memory-policy=1024 \$ARGS || perf record -q -e L1-dcache-load-misses:u -c 10007 -o l1.data -- taskset -c 2 $C --tier1-memory-policy=1024 \$ARGS
for ev in cyc br l1; do
  perf report -q --no-children --sort symbol -i \$ev.data 2>/dev/null | grep -i "memory\|walk\|clear\|overlap\|scan\|slots\|keys" | head -12 > sym-\$ev.txt
  perf report -q --no-children --sort srcline -i \$ev.data --symbols=ir_optimize_memory_lean,ir_memory_walk_lean,ir_memory_keys,ir_memory_clear,ir_memory_step_lean,ir_memory_scan,ir_memory_overlaps 2>/dev/null | head -40 > lines-\$ev.txt
done
EOI
chmod +x inner.sh
$X timeout 600 ./inner.sh > inner.log 2>&1 || { echo "perf failed"; exit 1; }
echo "run5 done"
