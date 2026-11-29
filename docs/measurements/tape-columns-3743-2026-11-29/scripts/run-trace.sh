#!/bin/bash
# run-trace.sh: on the 9700X, the instrumented generator (col_main.c over the tape path's sources with the marks)
# and the generator's own harness without them, built for znver5 with the staged clang; then, each run a hold, CPU 2:
# the plain counters of both, and the marks' counter for each of four events. Results in results/.
cd "$(dirname "$0")"
W=$PWD
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
flags="-O3 -g -march=znver5 -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Wno-unused-function"
mkdir -p results bin cap
./lock.sh "build trace" $clang $flags -Isrc-trace -Itrace trace/col_main.c -o bin/col-trace > results/build.log 2>&1 || { echo build failed; tail -5 results/build.log; exit 1; }
./lock.sh "build plain" $clang $flags -Isrc-g2 -I. gen_main.c -o bin/gen-g2 >> results/build.log 2>&1 || { echo build failed; tail -5 results/build.log; exit 1; }
./lock.sh "capture" taskset -c 2 bin/col-trace sqlite3.i --dump cap > results/capture.log 2>&1
for round in 1 2; do
  ./lock.sh "plain g2 $round" taskset -c 2 bin/gen-g2 sqlite3.i --repeat 31 --counters >> results/plain-g2.log 2>&1
  ./lock.sh "plain trace $round" taskset -c 2 bin/col-trace sqlite3.i --plain --repeat 31 >> results/plain-trace.log 2>&1
  for event in cycles misses instructions branches; do
    ./lock.sh "marks $event $round" taskset -c 2 bin/col-trace sqlite3.i --time $event --repeat 31 --out results/marks-$event-$round.txt >> results/marks.log 2>&1
  done
done
( cd cap && sha256sum marks.bin kinds.bin bindings.bin snap.bin ) > results/capture.sha256
touch results/trace.done
