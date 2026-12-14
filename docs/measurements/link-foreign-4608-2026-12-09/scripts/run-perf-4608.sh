#!/bin/bash
set -euo pipefail
D=$HOME/buster-fast-bench/4608-antigravity
export EXCLUSIVE_OWNER=antigravity-4608
export EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/4608

for wl in synth_o synthcpp_o buster_self synthcpp_g; do
  EXCLUSIVE_TITLE="4608 perf $wl.mt" ~/buster-fast-bench/exclusive.sh timeout -k 15 180 "$D/scripts/perf-collect-4608.sh" "$wl" 5
  echo "PERF_${wl}_OK"
  sleep 1
done

rm -rf /dev/shm/4608-antigravity
echo "PERF_4608_DONE"
