#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results/wave5-phases $D/results/wave5-perf
for inp in hello_pie sqlite_o synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave5 phases $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/phases-wave4.sh $D/lists/wave5-phases $D/results/wave5-phases $inp.$mode 5
    sleep 1
  done
done
python3 $D/scripts/summarize-phases.py $D/results/wave5-phases base,wave4,wave5,buster_ld | tee $D/results/wave5-phases/summary.txt
for spec in \
  "hello_pie.1t buster_ld_1t" \
  "sqlite_o.1t buster_ld_1t" \
  "synthcpp_o.1t wave5_1t" \
  "synthcpp_o.1t buster_ld_1t" \
  "synthcpp_o.mt wave5" \
  "synthcpp_o.mt buster_ld" \
  "synthcpp_g.mt wave5" \
  "synthcpp_g.mt buster_ld" \
  "synth_g.1t buster_ld_1t" \
  "synth_g.mt buster_ld" \
  "buster_self.mt buster_ld"
do
  set -- $spec
  EXCLUSIVE_TITLE="Wave5 perf $1.$2" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/perf-one.sh $D/lists/wave5 $D/results/wave5-perf $1 $2 1
  sleep 1
done
echo "Remaining perf.data:" $(find $D/results/wave5-perf -name '*.perf.data*' | wc -l)
echo WAVE5_PHASES_PERF_DONE
