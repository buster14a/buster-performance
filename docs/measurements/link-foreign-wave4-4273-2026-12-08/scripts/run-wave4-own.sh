#!/bin/bash
set -e
D=$HOME/buster-fast-bench/4273-antigravity
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273
mkdir -p $D/results/wave4-own $D/results/wave4-fresh

for inp in hello_pie hello_static sqlite_o sqlite_g raddbg; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave4 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave4 $D/results/wave4-own $inp.$mode 5 31 10 120
    sleep 1
  done
done
for inp in synth_o synth_g buster_self synthcpp_o; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="Wave4 bench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 $D/scripts/time-one.sh $D/lists/wave4 $D/results/wave4-own $inp.$mode 3 21 20 120
    sleep 1
  done
done
for mode in 1t mt; do
  EXCLUSIVE_TITLE="Wave4 bench synthcpp_g.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 240 $D/scripts/time-one.sh $D/lists/wave4 $D/results/wave4-own synthcpp_g.$mode 2 15 50 120
  sleep 1
done

for inp in synth_g synthcpp_g; do
  EXCLUSIVE_TITLE="Wave4 fresh $inp.mt" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 python3 $D/scripts/wave4-fresh.py $D/lists/wave4/$inp.mt.list $D/results/wave4-fresh $inp.mt 2 15
  sleep 1
done

python3 $D/scripts/summarize.py $D/results/wave4-own base,wave2,wave3,wave4,buster_ld | tee $D/results/wave4-own/summary.txt
python3 $D/scripts/summarize.py $D/results/wave4-own bald,wild,mold,lld,base,wave2,wave3,wave4,buster_ld > $D/results/wave4-own/summary-all.txt
echo WAVE4_BENCH_DONE
