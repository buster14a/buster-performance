#!/bin/bash
# run-order.sh: on the 9700X, a run a hold, CPU 2:
#  - stamp.c again (with the placed and bind passes), three times;
#  - the marks' counters of sqlite3.i with one compile a process, 15 processes an event (the predictor cannot have
#    seen the stream before), to set beside the 31 compiles in a process of run-trace.sh;
#  - the same 12,000 statements grouped by form and shuffled (order/gen_order.py), through the instrumented generator:
#    the capture of each, then one compile a process, 15 processes an event.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin results/fresh results/order
./lock.sh "build stamp 2" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function stamp/stamp.c -o bin/stamp2 > results/stamp2-build.log 2>&1 || { echo build failed; tail -5 results/stamp2-build.log; exit 1; }
for round in 1 2 3; do
  ./lock.sh "stamp2 $round" taskset -c 2 bin/stamp2 cap tpl --repeat 101 >> results/stamp2.log 2>&1
done
for event in cycles misses instructions; do
  ./lock.sh "fresh $event" bash -c 'for p in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do taskset -c 2 bin/col-trace sqlite3.i --time '$event' --repeat 1 --out results/fresh/marks-'$event'-$p.txt; done' >> results/fresh.log 2>&1
done
for name in grouped shuffled; do
  mkdir -p order/cap-$name
  ./lock.sh "order capture $name" taskset -c 2 bin/col-trace order/$name.i --dump order/cap-$name >> results/order.log 2>&1
  for event in cycles misses instructions; do
    ./lock.sh "order $name $event" bash -c 'for p in 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15; do taskset -c 2 bin/col-trace order/'$name'.i --time '$event' --repeat 1 --out results/order/'$name'-'$event'-$p.txt; done' >> results/order.log 2>&1
    ./lock.sh "order $name $event, 31 in a process" taskset -c 2 bin/col-trace order/$name.i --time $event --repeat 31 --out results/order/$name-$event-warm.txt >> results/order.log 2>&1
  done
done
touch results/order.done
