#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4608-antigravity
export EXCLUSIVE_OWNER=antigravity-4608
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4608
mkdir -p "$D/results/linkbench-own" "$D/results/fresh"

for inp in hello_pie hello_static sqlite_o sqlite_g raddbg; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="4608 linkbench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 "$D/scripts/time-one-4608.sh" "$D/lists" "$D/results/linkbench-own" "$inp.$mode" 5 31 10 120
    sleep 1
  done
done

for inp in synth_o synth_g buster_self synthcpp_o; do
  for mode in 1t mt; do
    EXCLUSIVE_TITLE="4608 linkbench $inp.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 "$D/scripts/time-one-4608.sh" "$D/lists" "$D/results/linkbench-own" "$inp.$mode" 3 21 20 120
    sleep 1
  done
done

for mode in 1t mt; do
  EXCLUSIVE_TITLE="4608 linkbench synthcpp_g.$mode" ~/buster-fast-bench/exclusive.sh timeout -k 10 240 "$D/scripts/time-one-4608.sh" "$D/lists" "$D/results/linkbench-own" "synthcpp_g.$mode" 2 15 50 120
  sleep 1
done

for inp in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  EXCLUSIVE_TITLE="4608 fresh $inp.mt" ~/buster-fast-bench/exclusive.sh timeout -k 10 180 python3 "$D/scripts/fresh-4608.py" "$D/lists/$inp.mt.list" "$D/results/fresh" "$inp.mt" 2 15 > "$D/results/fresh/$inp.mt.log" 2>&1
  sleep 1
done

EXCLUSIVE_TITLE="4608 gate_bench 9" ~/buster-fast-bench/exclusive.sh timeout -k 15 480 python3 "$D/scripts/gate_bench.py" 9 > "$D/results/gate_bench.txt" 2>&1
sleep 1

EXCLUSIVE_TITLE="4608 standalone cur 9" ~/buster-fast-bench/exclusive.sh timeout -k 15 240 python3 "$D/scripts/standalone-4608.py" 9 > "$D/results/standalone_cur.txt" 2>&1
sleep 1

python3 "$D/scripts/summarize-4608.py" "$D/results/linkbench-own" "main,cur" "$D/results/fresh" > "$D/results/summary.txt"
python3 "$D/scripts/summarize-4608.py" "$D/results/linkbench-own" "bald,wild,mold,lld,main,cur" "$D/results/fresh" > "$D/results/summary-all.txt"
cat "$D/results/summary.txt"
echo "BENCH_4608_DONE"
