#!/bin/bash
# pads.sh: both arms built at 7 placements (a hold each), then 2 rounds of every placement of each arm, every run its
# own waiter (stage.sh's run, NAME base-pPAD or head-pPAD, turn rROUND).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
mkdir -p results
./lock.sh "build harness placements base" ./mkpads.sh base "$W/base" > results/mkpads-base.out 2>&1
./lock.sh "build harness placements head" ./mkpads.sh head "$W/head" > results/mkpads-head.out 2>&1
touch results/pads-built.done
for r in 1 2; do
  for pad in 0 48 528 1584 2560 4128 6000; do
    for n in base head; do
      ./stage.sh pads "r$r" "$n-p$pad" &
    done
  done
done
wait
touch results/pads-all.done
