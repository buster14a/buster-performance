#!/usr/bin/env bash
# The whole sequence, detached: builds (one hold each), then the gates (one hold per wf_bench run).
set -uo pipefail
DIR=~/buster-fast-bench/5266-claude
cd "$DIR"
mkdir -p out
./lock.sh timeout -k 5 300 ./build_bench.sh > out/build_bench.log 2>&1
grep -q "build exit 0" out/build_bench.log || { echo "build_bench failed" > out/STATUS; exit 1; }
for n in base cand; do
  ./lock.sh timeout -k 5 600 ./build.sh "$n" > "out/build_$n.log" 2>&1
  grep -q "build exit 0" "out/build_$n.log" || { echo "build $n failed" > out/STATUS; exit 1; }
done
./gates.sh > out/gates.log 2>&1
echo "all done" > out/STATUS
