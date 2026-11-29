#!/bin/bash
# run-stamp.sh: on the 9700X, stamp.c built for znver5 with the staged clang, then on the capture and the templates
# learn.py made of it, CPU 2, a run a hold, three times.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin
./lock.sh "build stamp" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function stamp/stamp.c -o bin/stamp > results/stamp-build.log 2>&1 || { echo build failed; tail -5 results/stamp-build.log; exit 1; }
for round in 1 2 3; do
  ./lock.sh "stamp $round" taskset -c 2 bin/stamp cap tpl --repeat 101 >> results/stamp.log 2>&1
done
touch results/stamp.done
