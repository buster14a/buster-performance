#!/bin/bash
# run-defer1.sh: on the 9700X, the defer emulation (defer/col_defer.c in a copy of the tape generator's sources) on
# sqlite3.c's stream beside the unchanged generator: one compile a process, 16 processes a variant and round, two
# rounds, a hold a variant, CPU 2. A line a process: the four counters around the compile and the flush's parts.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results bin
./lock.sh "build defer" bash -c "$clang $flags -Isrc-defer -Idefer defer/col_main.c -o bin/col-defer && $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace2" > results/defer1-build.log 2>&1 || { echo build failed; tail -5 results/defer1-build.log; exit 1; }
run() {
  name=$1; shift
  ./lock.sh "defer1 $name" bash -c 'for p in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do echo "== '"$name"'"; taskset -c 2 "$@" sqlite3.i --plain --repeat 1; done' bash "$@" >> results/defer1.log 2>&1
}
for round in 1 2; do
  run unchanged bin/col-trace2
  run off bin/col-defer
  run first-2048 bin/col-defer --defer 2048 --defer-first
  run source-2048 bin/col-defer --defer 2048 --defer-source
  run sorted-2048 bin/col-defer --defer 2048
  run sorted-2048-no-ifs bin/col-defer --defer 2048 --defer-no-ifs
  run sorted-1 bin/col-defer --defer 1
  run sorted-256 bin/col-defer --defer 256
  run sorted-512 bin/col-defer --defer 512
  run sorted-1024 bin/col-defer --defer 1024
  run sorted-4096 bin/col-defer --defer 4096
  run sorted-8192 bin/col-defer --defer 8192
  run sorted-all bin/col-defer --defer 65000
done
touch results/defer1.done
