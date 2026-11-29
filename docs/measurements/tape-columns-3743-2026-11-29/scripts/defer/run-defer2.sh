#!/bin/bash
# run-defer2.sh: on the 9700X, the defer emulation's second round: the shadow kept to a batch's tokens, the second
# pass asking ahead for the next statements' tokens, shorter keys; and the first pass by the marks' counters beside
# the same build with the emulation off. One compile a process, 16 processes a variant and round (3 for the marks'
# instructions), two rounds of the plain runs, a hold a variant, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results/defer2 bin
./lock.sh "build defer" bash -c "$clang $flags -Isrc-defer -Idefer defer/col_main.c -o bin/col-defer && $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace2" > results/defer2-build.log 2>&1 || { echo build failed; tail -5 results/defer2-build.log; exit 1; }
run() {
  name=$1; shift
  ./lock.sh "defer2 $name" bash -c 'for p in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16; do echo "== '"$name"'"; taskset -c 2 "$@" sqlite3.i --plain --repeat 1; done' bash "$@" >> results/defer2.log 2>&1
}
marks() {
  name=$1; event=$2; count=$3; shift 3
  ./lock.sh "defer2 marks $name $event" bash -c 'name=$1; event=$2; count=$3; shift 3; for p in $(seq 1 $count); do echo "== marks-$name-$event"; taskset -c 2 "$@" sqlite3.i --time $event --repeat 1 --out results/defer2/$name-$event-$p.txt; done' bash "$name" "$event" "$count" "$@" >> results/defer2-marks.log 2>&1
}
for round in 1 2; do
  run unchanged bin/col-trace2
  run off bin/col-defer
  run first-2048 bin/col-defer --defer 2048 --defer-first
  run source-2048 bin/col-defer --defer 2048 --defer-source
  run sorted-2048 bin/col-defer --defer 2048
  run sorted-1024 bin/col-defer --defer 1024
  run sorted-2048-p2 bin/col-defer --defer 2048 --defer-prefetch 2
  run sorted-2048-p4 bin/col-defer --defer 2048 --defer-prefetch 4
  run sorted-2048-p8 bin/col-defer --defer 2048 --defer-prefetch 8
  run source-2048-p4 bin/col-defer --defer 2048 --defer-source --defer-prefetch 4
  run sorted-512-p4 bin/col-defer --defer 512 --defer-prefetch 4
  run sorted-1024-p4 bin/col-defer --defer 1024 --defer-prefetch 4
  run sorted-4096-p4 bin/col-defer --defer 4096 --defer-prefetch 4
  run sorted-8192-p4 bin/col-defer --defer 8192 --defer-prefetch 4
  run sorted-2048-p4-k4 bin/col-defer --defer 2048 --defer-prefetch 4 --defer-key 4
  run sorted-2048-p4-k6 bin/col-defer --defer 2048 --defer-prefetch 4 --defer-key 6
  run sorted-2048-p4-no-ifs bin/col-defer --defer 2048 --defer-prefetch 4 --defer-no-ifs
done
for event in cycles misses; do
  marks off $event 16 bin/col-defer
  marks first $event 16 bin/col-defer --defer 2048 --defer-first
  marks sorted $event 16 bin/col-defer --defer 2048 --defer-prefetch 4
done
marks off instructions 3 bin/col-defer
marks first instructions 3 bin/col-defer --defer 2048 --defer-first
marks sorted instructions 3 bin/col-defer --defer 2048 --defer-prefetch 4
touch results/defer2.done
