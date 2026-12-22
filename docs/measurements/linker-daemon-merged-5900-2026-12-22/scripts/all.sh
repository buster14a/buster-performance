#!/bin/bash
# all.sh: the daemon's edits and the whole links, one hold after another
cd ~/buster-fast-bench/5900-claude; echo $$ > queue.pid
edits() { echo "== edits $1 $(date -u +%H:%M:%S)"; scripts/x.sh timeout -k 5 118 bash scripts/edits.sh $1 $2 $3; s=$?; echo "edits $1 exit $s $(date -u +%H:%M:%S)"; }
hold() { echo "== $* $(date -u +%H:%M:%S)"; scripts/x.sh timeout -k 5 118 bash scripts/hold.sh $*; s=$?; echo "$* exit $s $(date -u +%H:%M:%S)"; }
edits a 30 3
for h in a b; do hold synth_o 20 170 $h; hold synth_g 18 110 $h; hold buster_self 20 110 $h; hold synthcpp_o 30 200 $h; hold synthcpp_g 11 55 $h; done
edits b 30 3
echo finished
