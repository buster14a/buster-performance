#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4273-recap-antigravity
S=$D/scripts
EX=$HOME/buster-fast-bench/exclusive.sh
export EXCLUSIVE_OWNER=antigravity-4273
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4273

wait_idle() {
  for _ in $(seq 1 20); do
    if awk '$1 <= 1.5 {exit 0} {exit 1}' /proc/loadavg; then
      return 0
    fi
    sleep 2
  done
}

DAEMON_PY=$HOME/buster-fast-bench/4610-antigravity/scripts/bench-daemon-4610.py
COMP_BASE=$HOME/buster-fast-bench/4610-antigravity/bin/compiler-base
mkdir -p "$D/results/daemon"

wait_idle
sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 1 clean" "$EX" timeout -k 15 240 python3 "$DAEMON_PY" \
  --workloads hello_pie,hello_static,sqlite_o,sqlite_g,raddbg \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

wait_idle
sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 2 clean" "$EX" timeout -k 15 240 python3 "$DAEMON_PY" \
  --workloads synth_o,synth_g,buster_self \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

wait_idle
sleep 1
EXCLUSIVE_TITLE="4273 recap daemon batch 3 clean" "$EX" timeout -k 15 300 python3 "$DAEMON_PY" \
  --workloads synthcpp_o,synthcpp_g \
  --bld "$D/bin/buster-ld" --ldc "$D/bin/buster-ldc" --compiler-base "$COMP_BASE" \
  --results-dir "$D/results/daemon" --skip-sock

for inp in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
  wait_idle
  sleep 1
  EXCLUSIVE_TITLE="4273 recap ceiling $inp clean" "$EX" timeout -k 15 180 python3 "$S/ceiling_4273_recap.py" run "$inp"
done

python3 "$S/ceiling_4273_recap.py" summarize
echo "CLEAN_CD_DONE"
