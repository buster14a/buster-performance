#!/bin/bash
# perf profiles (instructions and cycles, below the throttle) of the compile with and without the pass.
set -uo pipefail
D=$HOME/buster-fast-bench/2826-claude-qnjokv
export EXCLUSIVE_OWNER=claude-2826 EXCLUSIVE_TITLE="Memory value numbering: where the pass's compile cost goes (#2826)" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/2826
X=$HOME/buster-fast-bench/exclusive.sh
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
C=$D/src2/build/compiler
mkdir -p $D/perf && cd $D/perf
cat > inner.sh <<EOI
#!/bin/bash
set -e
cd $D/perf
for mode in t1 p16; do
  extra=""
  [ \$mode = p16 ] && extra="--tier1-memory-policy=16"
  for r in 1 2 3; do
    perf record -q -e instructions:u -c 200003 -o ins-\$mode-\$r.data -- taskset -c 2 $C --tier1 \$extra --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c -o x-\$mode.o
    perf record -q -e cycles:u -c 200003 -o cyc-\$mode-\$r.data -- taskset -c 2 $C --tier1 \$extra --lanes 1 -fno-asynchronous-unwind-tables -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE -I$sqlite -I$D/inputs -c $D/progs/speedtest1-unity.c -o x-\$mode.o
  done
done
EOI
chmod +x inner.sh
$X timeout 300 ./inner.sh > inner.log 2>&1 || { echo "perf failed"; exit 1; }
for mode in t1 p16; do
  for ev in ins cyc; do
    perf report -q --no-children --sort symbol -i $ev-$mode-1.data 2>/dev/null | head -60 > rep-$ev-$mode.txt
  done
done
echo "run3 done"
