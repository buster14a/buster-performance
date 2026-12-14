#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
root=$PWD/..
export EXCLUSIVE_OWNER=codex-1384 EXCLUSIVE_TITLE="Check RSS on the two original large liveness cases" EXCLUSIVE_LINK=https://github.com/buster14a/buster/issues/1384
lock=$HOME/buster-fast-bench/exclusive.sh
for shape in or statements; do
 for count in 16000 32000; do
  for tier in tier1 tier0; do
    key=$shape-$count-$tier
    flags=(--lanes 1 -march=znver5 -std=c17 -c "$shape-$count.c" -o "$key.o")
    if [[ $tier == tier1 ]]; then flags+=(--tier1 --tier1-strict --tier1-report); fi
    "$lock" timeout -k 5 120 taskset -c 2 perf stat -x, -e cycles:u,instructions:u,task-clock -o "$key.perf" "$root/1384-results/validate" run "$key.json" "$root/baseline" "${flags[@]}" > "$key.log" 2>&1
  done
 done
done
