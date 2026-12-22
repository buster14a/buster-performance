#!/bin/bash
# all.sh: whole links of the five inputs, two holds each, and two more of buster's own objects for the merge's cost
cd ~/buster-fast-bench/5899-claude; echo $$ > queue.pid
hold() { echo "== $* $(date -u +%H:%M:%S)"; scripts/x.sh timeout -k 5 118 bash scripts/hold.sh $*; s=$?; echo "$* exit $s $(date -u +%H:%M:%S)"; }
for h in a b; do hold buster_self 20 110 $h; hold synth_o 20 170 $h; hold synth_g 18 110 $h; hold synthcpp_o 30 200 $h; hold synthcpp_g 11 55 $h; done
for h in c d; do hold buster_self 20 110 $h; done
echo finished
