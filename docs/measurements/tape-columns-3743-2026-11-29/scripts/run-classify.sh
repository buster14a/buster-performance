#!/bin/bash
# run-classify.sh: on the 9700X, classify.c built for znver5 with the staged clang, then on the capture of the
# stream (cap/), CPU 2, a run a hold: every repeated shape in the tables, then the 4,096, 1,024 and 256 largest.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin
./lock.sh "build classify" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function classify/classify.c -o bin/classify > results/classify-build.log 2>&1 || { echo build failed; tail -5 results/classify-build.log; exit 1; }
for round in 1 2; do
  ./lock.sh "classify all $round" taskset -c 2 bin/classify cap --repeat 101 >> results/classify-all.log 2>&1
  for top in 4096 1024 256; do
    ./lock.sh "classify top $top $round" taskset -c 2 bin/classify cap --repeat 101 --top $top >> results/classify-top$top.log 2>&1
  done
done
touch results/classify.done
