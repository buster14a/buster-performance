#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4609-antigravity
export EXCLUSIVE_OWNER=antigravity-4609
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4609

for wl in synth_o synthcpp_o buster_self synthcpp_g; do
  EXCLUSIVE_TITLE="4609 perf $wl.mt" ~/buster-fast-bench/exclusive.sh timeout -k 15 180 "$D/scripts/perf-collect-4609.sh" "$wl" 5
  echo "PERF_${wl}_OK"
  sleep 1
done

rm -rf /dev/shm/4609-antigravity
echo "PERF_4609_DONE"
