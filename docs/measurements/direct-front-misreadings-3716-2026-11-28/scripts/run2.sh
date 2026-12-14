#!/bin/bash
# run2.sh: against main c1d531dc (#3715's front): both arms built at 7 placements (a hold each), then 2 rounds of every
# placement of each arm, every run its own waiter (stage.sh's run, NAME base2-pPAD or head2-pPAD, turn rROUND).
W=$(cd "$(dirname "$0")" && pwd)
cd "$W"
mkdir -p results
./lock.sh "build harness placements base2" ./mkpads.sh base2 "$W/base2" > results/mkpads-base2.out 2>&1
./lock.sh "build harness placements head2" ./mkpads.sh head2 "$W/head2" > results/mkpads-head2.out 2>&1
touch results/pads2-built.done
for r in 1 2; do
  for pad in 0 48 528 1584 2560 4128 6000; do
    for n in base2 head2; do
      ./stage.sh pads2 "r$r" "$n-p$pad" &
    done
  done
done
wait
touch results/pads2-all.done
