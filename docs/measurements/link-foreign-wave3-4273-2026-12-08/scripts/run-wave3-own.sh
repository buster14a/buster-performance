#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results/wave3-own $D/results/wave3-fresh

for inp in hello_pie hello_static sqlite_o sqlite_g raddbg; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave3 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave3 $D/results/wave3-own $inp.$mode 5 31 10 120
    sleep 1
  done
done
for inp in synth_o synth_g buster_self synthcpp_o; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave3 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave3 $D/results/wave3-own $inp.$mode 3 21 20 120
    sleep 1
  done
done
for mode in 1t mt; do
  EXCLUSIVE_TITLE="Wave3 bench synthcpp_g.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 240 $D/scripts/time-one.sh $D/lists/wave3 $D/results/wave3-own synthcpp_g.$mode 2 15 50 120
  sleep 1
done

for inp in synth_g synthcpp_g; do
  EXCLUSIVE_TITLE="Wave3 fresh $inp.mt" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 python3 $D/scripts/wave3-fresh.py $D/lists/wave3/$inp.mt.list $D/results/wave3-fresh $inp.mt 2 15
  sleep 1
done

python3 $D/scripts/summarize.py $D/results/wave3-own base,wave1,wave2,wave3 | tee $D/results/wave3-own/summary.txt
python3 $D/scripts/summarize.py $D/results/wave3-own bald,wild,mold,lld,base,wave1,wave2,wave3 > $D/results/wave3-own/summary-all.txt
echo WAVE3_BENCH_DONE
