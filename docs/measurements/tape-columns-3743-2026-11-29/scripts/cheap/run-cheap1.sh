#!/bin/bash
# run-cheap1.sh: on the 9700X, the dispatch program (a handler a kind, a jump at each handler's end) over the kinds
# of the statements that can be compiled away from their place, in mkorders.py's orders; each token seen once a
# process, 20 processes a stream; a round of all the streams a hold, twice, CPU 2.
cd "$(dirname "$0")"
clang=$(ls -d ~/.cache/buster/benchpress-clang/*/bin | head -1)/clang
mkdir -p results bin
./lock.sh "build dispatch" $clang -O2 -march=znver5 -w sorted/d_raw.c -o bin/d_raw > results/cheap1-build.log 2>&1 || { echo build failed; exit 1; }
for round in 1 2; do
  ./lock.sh "dispatch over cheap orders $round" bash -c 'for f in cheap/streams/empty.bin cheap/streams/kept-*.bin; do echo "== d_raw $(basename $f .bin)"; taskset -c 2 perf stat -r 20 -e cycles:u,instructions:u,branches:u,branch-misses:u bin/d_raw $f 2>&1 | grep -E "cycles:u|instructions:u|branches:u|branch-misses:u"; done' >> results/cheap1.log 2>&1
done
touch results/cheap1.done
