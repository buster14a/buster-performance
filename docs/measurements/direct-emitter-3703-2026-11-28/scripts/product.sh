#!/bin/bash
# product.sh ROUNDS: the job's build (BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0, Release) of prod-base (main) and
# prod-head (the change), each under the lock by itself, then the job's step "Hold sqlite3.c's compile to its
# instructions' baseline" on each, alternating, ROUNDS rounds, each run under the lock; results/product/.
cd ~/buster-fast-bench/3703-claude-emit
W=$PWD
mkdir -p results/product
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
for t in prod-base prod-head; do
  (cd $t && BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 $W/run1b.sh "job build $t" timeout 1200 ./build.sh --config Release) > results/product/build-$t.log 2>&1
  echo "exit $?" >> results/product/build-$t.log
done
for r in $(seq $1); do
  for t in prod-base prod-head; do
    (cd $t && $W/run1.sh "instructions' baseline step, $t" ./build/compiler measure-compile --runs 3 --instructions-baseline tools/ci/compile-instructions.txt -- \
      -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c") > results/product/measure-$t-$r.log 2>&1
    echo "exit $?" >> results/product/measure-$t-$r.log
  done
done
echo finished > results/product/done
