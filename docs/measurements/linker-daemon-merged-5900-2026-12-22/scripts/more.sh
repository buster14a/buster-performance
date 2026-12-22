#!/bin/bash
# more.sh: two more holds of the daemon's edits after all.sh's twelve, of the same size, and the look-up's microbenchmark
cd ~/buster-fast-bench/5900-claude; echo $$ > queue.pid
edits() { echo "== edits $1 $(date -u +%H:%M:%S)"; scripts/x.sh timeout -k 5 118 bash scripts/edits.sh $1 $2 $3; s=$?; echo "edits $1 exit $s $(date -u +%H:%M:%S)"; }
edits c 30 3
edits d 30 3
(cd has && ../scripts/x.sh timeout 30 ./has2 pool-synth_o pool-self > ../results/has.txt; echo "has exit $?")
echo finished
