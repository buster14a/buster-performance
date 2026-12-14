#!/bin/bash
# run-stamp3.sh: on the 9700X, stamp.c as it ended (the bind pass three ways), three times, a run a hold, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
while [ ! -f results/order.done ]; do sleep 5; done
./lock.sh "build stamp 3" $clang -O3 -g -march=znver5 -Wall -Wextra -Wno-unused-function stamp/stamp.c -o bin/stamp3 > results/stamp3-build.log 2>&1 || { echo build failed; tail -5 results/stamp3-build.log; exit 1; }
for round in 1 2 3; do
  ./lock.sh "stamp3 $round" taskset -c 2 bin/stamp3 cap tpl --repeat 101 >> results/stamp3.log 2>&1
done
touch results/stamp3.done
