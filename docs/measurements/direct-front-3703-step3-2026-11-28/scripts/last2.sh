#!/bin/bash
# last2.sh: the as-built tree's readings (head8: main 5fec6ce with the two-pass front, its small units' table and
# look-ahead as built) beside main's own (base7), each run a hold of the lock: the harness built, the stage counters
# in turn three times, the small units twice (with head7's harness, the tree before the small units' changes), each
# one's profile by function (cycles, then instructions), then the product as the 9700X job builds it
# (BUSTER_HOST_ARCH=znver5, Release, no debug information) and the job's count of sqlite3.c's compile
# (measure-compile --runs 3): the number tools/ci/compile-instructions.txt states.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
./lock.sh "build hf8" ./mk.sh hf8 tree-head8 > results/f6-build-hf8.log 2>&1
[ -x bin/direct-base7 ] || ./lock.sh "build base7" ./mk.sh base7 tree-base7 > results/f4-build-base7.log 2>&1
[ -x bin/direct-hf7 ] || ./lock.sh "build hf7" ./mk.sh hf7 tree-head7 > results/f4-build-hf7.log 2>&1
STAGE_TAG=8 ./stage.sh f6 3 hf8 base7
touch results/last2-stage.done
./small.sh f6 2 base7 hf8 hf7
touch results/last2-small.done
./prof.sh hf8 cycles > results/prof-hf8.out 2>&1
./prof.sh base7 cycles > results/prof-base7.out 2>&1
./prof.sh hf8 instructions > results/prof-hf8-i.out 2>&1
./prof.sh base7 instructions > results/prof-base7-i.out 2>&1
touch results/last2-prof.done
sqlite=/var/lib/buster-9700x/corpora/preprocessor-391e729af658/sqlite
cd tree-head8
(bash tools/ci/session-toolchain.sh stage > "$W/results/f7-toolchain.log" 2>&1)
BUSTER_HOST_ARCH=znver5 BUSTER_DEBUG_INFO=0 LOCK_TIMEOUT=3000 "$W/lock.sh" "build the product (the job's count of the compile)" ./build.sh --config Release > "$W/results/f7-build.log" 2>&1
"$W/lock.sh" "the job's count of the compile" taskset -c 2 ./build/compiler measure-compile --runs 3 -- -c -DSQLITE_OMIT_LOAD_EXTENSION -DSQLITE_THREADSAFE=0 -DSQLITE_ENABLE_MEMSYS5 -DSQLITE_ENABLE_RTREE "-I$sqlite" "$sqlite/sqlite3.c" > "$W/results/f7-measure-compile.out" 2>&1
touch "$W/results/last2-product.done"
cd "$W"
STAGE_TAG=8 ./stage.sh f6b 1 hf7 hf8 base7
touch results/last2.done
