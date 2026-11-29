#!/bin/bash
# run-reorder.sh: on the 9700X, sqlite3.c's own expression statements and `if` heads appended to the unit in four
# orders (reorder/reorder.py), through the instrumented generator: each order's capture, then the marks' counters,
# one compile a process, 15 processes an event (3 for instructions), a hold an event and order, CPU 2. The trace
# harness is rebuilt first (it now writes the strings' bytes and the token a bail is at).
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results/reorder
./lock.sh "build trace 2" $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace2 > results/reorder-build.log 2>&1 || { echo build failed; tail -5 results/reorder-build.log; exit 1; }
for name in source sorted shuffled windowed; do
  mkdir -p reorder/cap-$name
  ./lock.sh "reorder capture $name" taskset -c 2 bin/col-trace2 reorder/gen/$name.i --dump reorder/cap-$name >> results/reorder.log 2>&1
done
for round in 1 2; do
  for name in source sorted shuffled windowed; do
    for event in cycles misses; do
      ./lock.sh "reorder $name $event $round" bash -c 'for p in 1 2 3 4 5 6 7 8; do taskset -c 2 bin/col-trace2 reorder/gen/'$name'.i --time '$event' --repeat 1 --out results/reorder/'$name'-'$event'-'$round'-$p.txt; done' >> results/reorder.log 2>&1
    done
  done
done
for name in source sorted shuffled windowed; do
  ./lock.sh "reorder $name instructions" bash -c 'for p in 1 2 3; do taskset -c 2 bin/col-trace2 reorder/gen/'$name'.i --time instructions --repeat 1 --out results/reorder/'$name'-instructions-1-$p.txt; done' >> results/reorder.log 2>&1
  ./lock.sh "reorder $name plain" taskset -c 2 bin/col-trace2 reorder/gen/$name.i --plain --repeat 15 >> results/reorder-plain.log 2>&1
done
touch results/reorder.done
