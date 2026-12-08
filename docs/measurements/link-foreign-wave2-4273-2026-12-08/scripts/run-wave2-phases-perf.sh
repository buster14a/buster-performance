#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
for inp in hello_pie sqlite_o synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave2 phases $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/phases.sh $D/lists/wave2 $D/results/wave2-phases $inp.$mode 5
    sleep 1
  done
done
for spec in "synthcpp_o.1t wave2_1t" "synthcpp_o.mt wave2" "synthcpp_g.mt wave2" "synth_g.1t wave2_1t" "synth_g.mt wave2" "buster_self.mt wave2"; do
  set -- $spec
  EXCLUSIVE_TITLE="Wave2 perf $1.$2" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/perf-one.sh $D/lists/wave2 $D/results/wave2-perf $1 $2 1
  sleep 1
done
echo WAVE2_PHASES_PERF_DONE
