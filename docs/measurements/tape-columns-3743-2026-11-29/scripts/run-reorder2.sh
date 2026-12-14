#!/bin/bash
# run-reorder2.sh: on the 9700X, one more order of run-reorder.sh's statements: sorted by kinds and then by the
# names' binding kinds and types' classes. The capture, then the marks' counters, one compile a process, 16
# processes an event (3 for instructions), CPU 2; and the source and sorted orders again in the same script, so that
# the three are read minutes apart.
cd "$(dirname "$0")"
mkdir -p reorder/cap-sorted2 results/reorder2
./lock.sh "reorder capture sorted2" taskset -c 2 bin/col-trace2 reorder/gen/sorted2.i --dump reorder/cap-sorted2 >> results/reorder2.log 2>&1
for round in 1 2; do
  for name in source sorted sorted2; do
    for event in cycles misses; do
      ./lock.sh "reorder2 $name $event $round" bash -c 'for p in 1 2 3 4 5 6 7 8; do taskset -c 2 bin/col-trace2 reorder/gen/'$name'.i --time '$event' --repeat 1 --out results/reorder2/'$name'-'$event'-'$round'-$p.txt; done' >> results/reorder2.log 2>&1
    done
  done
done
for name in source sorted sorted2; do
  ./lock.sh "reorder2 $name instructions" bash -c 'for p in 1 2 3; do taskset -c 2 bin/col-trace2 reorder/gen/'$name'.i --time instructions --repeat 1 --out results/reorder2/'$name'-instructions-1-$p.txt; done' >> results/reorder2.log 2>&1
done
touch results/reorder2.done
