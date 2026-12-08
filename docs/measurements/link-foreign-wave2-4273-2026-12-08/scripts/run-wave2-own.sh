#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results/wave2-own $D/results/wave2-fresh

for inp in hello_pie hello_static sqlite_o sqlite_g raddbg; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave2 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave2 $D/results/wave2-own $inp.$mode 5 31 10 120
    sleep 1
  done
done
for inp in synth_o synth_g buster_self synthcpp_o; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave2 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave2 $D/results/wave2-own $inp.$mode 3 21 20 120
    sleep 1
  done
done
for mode in 1t mt; do
  EXCLUSIVE_TITLE="Wave2 bench synthcpp_g.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 240 $D/scripts/time-one.sh $D/lists/wave2 $D/results/wave2-own synthcpp_g.$mode 2 15 50 120
  sleep 1
done

for inp in synth_g synthcpp_g; do
  EXCLUSIVE_TITLE="Wave2 fresh $inp.mt" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 python3 $D/scripts/wave2-fresh.py $D/lists/wave2/$inp.mt.list $D/results/wave2-fresh $inp.mt 2 15
  sleep 1
done

python3 $D/scripts/summarize.py $D/results/wave2-own base,wave1,wave2 | tee $D/results/wave2-own/summary.txt
echo WAVE2_BENCH_DONE
