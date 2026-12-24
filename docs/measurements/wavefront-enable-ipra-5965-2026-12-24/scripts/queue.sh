#!/usr/bin/env bash
set -euo pipefail
cd "$HOME/buster-fast-bench/5965-agy"
rm -f out/QUEUE_DONE out/QUEUE_FAIL
run_hold() {
  local n="$1"; shift
  echo "$(date -u +%T) START $n"
  if scripts/lock.sh timeout -k 5 115 "$@" > "out/$n.log" 2>&1; then
    echo "$(date -u +%T) DONE  $n"
  else
    local rc=$?
    echo "$(date -u +%T) FAIL  $n (exit $rc)"
    echo "$n exit $rc" > out/QUEUE_FAIL
    exit "$rc"
  fi
  sleep 5
}

for p in 0 528 1040 1584; do
  run_hold "opt_p$p" scripts/hold_opt_pad.sh "$p"
done
for p in 0 48 1040; do
  run_hold "cc_p$p" scripts/hold_cc_pad.sh "$p"
done
run_hold "cnt_opt" scripts/hold_counters.sh buster-wf-opt sqlite shell lua musl
run_hold "cnt_cc"  scripts/hold_counters.sh buster-wf-cc  sqlite shell lua raddbg radbin lnk musl

echo "$(date -u +%T) ALL TIMING DONE"
touch out/QUEUE_DONE
