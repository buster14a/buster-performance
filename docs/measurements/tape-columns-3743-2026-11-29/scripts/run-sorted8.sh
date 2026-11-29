#!/bin/bash
# run-sorted8.sh: on the 9700X, classify.c with its sort pass, twice; then the dispatch program over the statements
# sorted by their first eight kinds alone and sorted inside windows of 2,048, beside the source and the fully
# sorted streams again; 20 processes a stream, a stream a hold, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
./lock.sh "build classify 2" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function classify/classify.c -o bin/classify2 > results/classify2-build.log 2>&1 || { echo build failed; exit 1; }
for round in 1 2; do
  ./lock.sh "classify2 $round" taskset -c 2 bin/classify2 cap --repeat 101 >> results/classify2.log 2>&1
done
for round in 1 2; do
  for stream in empty all-source all-sorted all-sorted8 all-windowed once-source once-sorted once-sorted8 once-windowed repeated-sorted8 repeated-windowed; do
    echo "== d_raw $stream" >> results/sorted8.log
    ./lock.sh "dispatch d_raw $stream $round" taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u bin/d_raw sorted/$stream.bin >> results/sorted8.log 2>&1
  done
done
touch results/sorted8.done
