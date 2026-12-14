#!/bin/bash
# run.sh: the two harnesses built (each a hold of the lock), then 8 stage runs of each, every run its own waiter.
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
mkdir -p results
./lock.sh "build harness base" ./mk.sh base "$W/base" > results/mk-base.out 2>&1
./lock.sh "build harness head" ./mk.sh head "$W/head" > results/mk-head.out 2>&1
touch results/built.done
for turn in 1 2 3 4 5 6 7 8; do
  for name in base head; do
    ./stage.sh stage "$turn" "$name" &
  done
done
wait
touch results/all.done
