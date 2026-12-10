#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-recap-antigravity
S=$D/scripts
EX=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273

python3 "$S/gen_lists_4273_recap.py"

# Suite B2: 10-workload output ELF byte sizes
sleep 1
EXCLUSIVE_TITLE="4273 recap output sizes" "$EX" timeout -k 15 120 python3 "$S/fresh_and_sizes_4273_recap.py" sizes

# Suite A: 10-workload linkbench warm peer matrix (1t & mt)
mkdir -p "$D/results/linkbench"
for inp in hello_pie hello_static sqlite_o sqlite_g raddbg; do
  for mode in 1t mt; do
    sleep 1
    EXCLUSIVE_TITLE="4273 recap linkbench $inp.$mode" "$EX" timeout -k 10 180 "$S/time_one_4273_recap.sh" "$D/lists" "$D/results/linkbench" "$inp.$mode" 5 31 10 120
  done
done

for inp in synth_o synth_g buster_self synthcpp_o; do
  for mode in 1t mt; do
    sleep 1
    EXCLUSIVE_TITLE="4273 recap linkbench $inp.$mode" "$EX" timeout -k 10 180 "$S/time_one_4273_recap.sh" "$D/lists" "$D/results/linkbench" "$inp.$mode" 3 21 20 120
  done
done

for mode in 1t mt; do
  sleep 1
  EXCLUSIVE_TITLE="4273 recap linkbench synthcpp_g.$mode" "$EX" timeout -k 10 240 "$S/time_one_4273_recap.sh" "$D/lists" "$D/results/linkbench" "synthcpp_g.$mode" 2 15 50 120
done

# Suite B1: mt-fresh on the 5 large workloads
mkdir -p "$D/results/fresh"
for inp in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  sleep 1
  EXCLUSIVE_TITLE="4273 recap mt-fresh $inp" "$EX" timeout -k 10 180 python3 "$S/fresh_and_sizes_4273_recap.py" fresh "$inp" 2 15 > "$D/results/fresh/$inp.mt.log" 2>&1 || { cat "$D/results/fresh/$inp.mt.log" >&2; exit 1; }
  cat "$D/results/fresh/$inp.mt.log"
done

# Suite C: 10-workload daemon incremental (buster-ldc vs bald --incremental) in 3 short holds
DAEMON_PY=$HOME/buster-fast-bench/4610-antigravity/scripts/bench-daemon-4610.py
COMP_BASE=$HOME/buster-fast-bench/4610-antigravity/bin/compiler-base
mkdir -p "$D/results/daemon"

sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 1" "$EX" timeout -k 15 240 python3 "$DAEMON_PY" \
  --workloads hello_pie,hello_static,sqlite_o,sqlite_g,raddbg \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 2" "$EX" timeout -k 15 240 python3 "$DAEMON_PY" \
  --workloads synth_o,synth_g,buster_self \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 3" "$EX" timeout -k 15 300 python3 "$DAEMON_PY" \
  --workloads synthcpp_o,synthcpp_g \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

# Suite D: Machine ceiling profiling (--time + perf stat + perf record) on 5 large workloads
for inp in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  sleep 1
  EXCLUSIVE_TITLE="4273 recap ceiling $inp" "$EX" timeout -k 15 180 python3 "$S/ceiling_4273_recap.py" run "$inp"
done

python3 "$S/ceiling_4273_recap.py" summarize
echo "ALL_4273_RECAP_SUITES_DONE"
