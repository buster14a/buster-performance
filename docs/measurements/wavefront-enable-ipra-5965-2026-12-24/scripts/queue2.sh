#!/usr/bin/env bash
set -euo pipefail
cd "$HOME/buster-fast-bench/5965-agy"
rm -f out/QUEUE2_DONE out/QUEUE2_FAIL
run_hold() {
  local tlim="$1" n="$2"; shift 2
  echo "$(date -u +%T) START $n"
  if scripts/lock.sh timeout -k 5 "$tlim" "$@" > "out/$n.log" 2>&1; then
    echo "$(date -u +%T) DONE  $n"
  else
    local rc=$?
    echo "$(date -u +%T) FAIL  $n (exit $rc)"
    rm -f /dev/shm/5965-agy/wf_bench-*
    echo "$n exit $rc" > out/QUEUE2_FAIL
    exit "$rc"
  fi
  rm -f /dev/shm/5965-agy/wf_bench-*
  sleep 5
}

run_hold 135 opt_musl_p0        scripts/hold_opt_one.sh 0 musl
run_hold 115 opt_ssl_p528_p1040 scripts/hold_opt_ssl.sh 528 1040
run_hold 135 opt_musl_p528      scripts/hold_opt_one.sh 528 musl
run_hold 135 opt_musl_p1040     scripts/hold_opt_one.sh 1040 musl
run_hold 115 cc_p0              scripts/hold_cc_pad.sh 0
run_hold 115 cc_p48             scripts/hold_cc_pad.sh 48
run_hold 115 cc_p1040_and_cnt   scripts/hold_cc_and_cnt.sh 1040

echo "$(date -u +%T) ALL QUEUE2 DONE"
touch out/QUEUE2_DONE
