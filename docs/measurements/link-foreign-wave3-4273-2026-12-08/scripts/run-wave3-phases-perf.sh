#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
for inp in hello_pie sqlite_o synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave3 phases $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/phases.sh $D/lists/wave3-phases $D/results/wave3-phases $inp.$mode 5
    sleep 1
  done
done
for spec in "synthcpp_o.1t wave3_1t" "synthcpp_o.mt wave3" "synthcpp_g.mt wave3" "synth_g.1t wave3_1t" "synth_g.mt wave3" "buster_self.mt wave3"; do
  set -- $spec
  EXCLUSIVE_TITLE="Wave3 perf $1.$2" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/perf-one.sh $D/lists/wave3 $D/results/wave3-perf $1 $2 1
  sleep 1
done
echo WAVE3_PHASES_PERF_DONE
