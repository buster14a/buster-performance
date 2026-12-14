#!/bin/bash
# run-defer3.sh: on the 9700X, the defer emulation's third round: the keys' sort in fewer passes (--defer-order 1:
# the first four kinds exactly, then a 12-bit hash of the key, three 12-bit passes; 2: the first two kinds and the
# hash, two passes; 3: the whole key in four 12-bit passes; 0: the whole key in six 8-bit passes). One compile a
# process, 16 processes a variant and round, two rounds, a hold a variant, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results bin
./lock.sh "build defer" bash -c "$clang $flags -Isrc-defer -Idefer defer/col_main.c -o bin/col-defer && $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace2" > results/defer3-build.log 2>&1 || { echo build failed; tail -5 results/defer3-build.log; exit 1; }
run() {
  name=$1; shift
  ./lock.sh "defer3 $name" bash -c 'for p in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do echo "== '"$name"'"; taskset -c 2 "$@" sqlite3.i --plain --repeat 1; done' bash "$@" >> results/defer3.log 2>&1
}
for round in 1 2; do
  run unchanged bin/col-trace2
  run off bin/col-defer
  for batch in 2048 8192; do
    for order in 0 1 2 3; do
      run sorted-$batch-p4-o$order bin/col-defer --defer $batch --defer-prefetch 4 --defer-order $order
    done
  done
  run sorted-4096-p4-o1 bin/col-defer --defer 4096 --defer-prefetch 4 --defer-order 1
  run sorted-16384-p4-o1 bin/col-defer --defer 16384 --defer-prefetch 4 --defer-order 1
  run sorted-8192-p4-o1-no-ifs bin/col-defer --defer 8192 --defer-prefetch 4 --defer-order 1 --defer-no-ifs
  run source-8192-p4 bin/col-defer --defer 8192 --defer-prefetch 4 --defer-source
done
touch results/defer3.done
