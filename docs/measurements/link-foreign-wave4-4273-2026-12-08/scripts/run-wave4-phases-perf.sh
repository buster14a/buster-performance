#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
for inp in hello_pie sqlite_o synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave4 phases $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/phases-wave4.sh $D/lists/wave4-phases $D/results/wave4-phases $inp.$mode 5
    sleep 1
  done
done
for spec in \
  "hello_pie.1t buster_ld_1t" \
  "sqlite_o.1t buster_ld_1t" \
  "synthcpp_o.1t wave4_1t" \
  "synthcpp_o.1t buster_ld_1t" \
  "synthcpp_o.mt wave4" \
  "synthcpp_o.mt buster_ld" \
  "synthcpp_g.mt wave4" \
  "synthcpp_g.mt buster_ld" \
  "synth_g.1t buster_ld_1t" \
  "synth_g.mt buster_ld" \
  "buster_self.mt buster_ld"
do
  set -- $spec
  EXCLUSIVE_TITLE="Wave4 perf $1.$2" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/perf-one.sh $D/lists/wave4 $D/results/wave4-perf $1 $2 1
  sleep 1
done
echo WAVE4_PHASES_PERF_DONE
