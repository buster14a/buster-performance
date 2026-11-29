#!/bin/bash
# run-cheap2.sh: on the 9700X, sqlite3.c's own expression statements and `if` heads appended to the unit in cheap
# orders (reorder/reorder.py with cheap/mkorders.py's orders.txt), through the instrumented generator: each order's
# capture, then the marks' counters, one compile a process, 8 processes an event and round, two rounds (3 processes
# for instructions), a hold an order and event, CPU 2. The source, windowed and sorted units are read again beside
# them.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results/cheap2 bin
./lock.sh "build trace" $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace2 > results/cheap2-build.log 2>&1 || { echo build failed; tail -5 results/cheap2-build.log; exit 1; }
names="source fn b256 b512 b2048-k2 b2048-k4 b2048-k8 windowed b8192 sorted"
for name in $names; do
  mkdir -p reorder/cap2-$name
  ./lock.sh "cheap2 capture $name" taskset -c 2 bin/col-trace2 reorder/gen2/$name.i --dump reorder/cap2-$name >> results/cheap2.log 2>&1
done
for round in 1 2; do
  for name in $names; do
    for event in cycles misses; do
      ./lock.sh "cheap2 $name $event $round" bash -c 'for p in 1 2 3 4 5 6 7 8; do taskset -c 2 bin/col-trace2 reorder/gen2/'$name'.i --time '$event' --repeat 1 --out results/cheap2/'$name'-'$event'-'$round'-$p.txt; done' >> results/cheap2.log 2>&1
    done
  done
done
for name in $names; do
  ./lock.sh "cheap2 $name instructions" bash -c 'for p in 1 2 3; do taskset -c 2 bin/col-trace2 reorder/gen2/'$name'.i --time instructions --repeat 1 --out results/cheap2/'$name'-instructions-1-$p.txt; done' >> results/cheap2.log 2>&1
done
touch results/cheap2.done
