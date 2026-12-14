#!/bin/bash
# run-stamp4.sh: on the 9700X, stamp.c as it ended (the bind passes last, so that their 11 MB columns don't empty
# the caches before the other rows), three times, a run a hold, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
./lock.sh "build stamp 4" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function stamp/stamp.c -o bin/stamp4 > results/stamp4-build.log 2>&1 || { echo build failed; tail -5 results/stamp4-build.log; exit 1; }
for round in 1 2 3; do
  ./lock.sh "stamp4 $round" taskset -c 2 bin/stamp4 cap tpl --repeat 101 >> results/stamp4.log 2>&1
done
touch results/stamp4.done
