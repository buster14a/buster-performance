#!/bin/bash
# run-sorted.sh: on the 9700X, the first round's dispatch program (a handler a kind, a jump at each handler's end;
# gen3.py) over the statement bodies' kinds in three orders, each token seen once a process, 20 processes a stream,
# a stream a hold, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin
./lock.sh "build dispatch" $clang -O2 -march=znver5 -w sorted/d_raw.c -o bin/d_raw > results/sorted-build.log 2>&1 || { echo build failed; exit 1; }
./lock.sh "build dispatch ahead" $clang -O2 -march=znver5 -w sorted/d_raw_ahead.c -o bin/d_raw_ahead >> results/sorted-build.log 2>&1 || { echo build failed; exit 1; }
for round in 1 2; do
  for prog in d_raw d_raw_ahead; do
    for stream in empty all-source all-sorted all-shuffled once-source once-sorted once-shuffled repeated-source repeated-sorted repeated-shuffled; do
      echo "== $prog $stream" >> results/sorted.log
      ./lock.sh "dispatch $prog $stream $round" taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u bin/$prog sorted/$stream.bin >> results/sorted.log 2>&1
    done
  done
done
touch results/sorted.done
