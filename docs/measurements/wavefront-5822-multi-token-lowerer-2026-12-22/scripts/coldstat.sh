#!/usr/bin/env bash
# benchpress side: coldstat.sh "BINS" "CORPORA" RUNS: counters of cold runs of the shipped drivers, a run's mean.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh
for c in $2; do for b in $1; do
  args_for "$c" "$T/cs_$c.o"; bin="$D/bin-$b/buster-wf-cc"; l=""
  for ev in page-faults,cycles:u,cycles:k,instructions:u,branch-misses:u L1-icache-load-misses:u,L1-iTLB-load-misses:u,iTLB-load-misses:u,instructions:k; do
    l="$l $(cd "$RUNDIR"; taskset -c 2 perf stat -x, -r "$3" -e "$ev" "$bin" "${ARGS[@]}" 2>&1 >/dev/null | awk -F, '$3!=""{printf "%s %.4g  ", $3, $1}')"
  done; echo "$c $b $l"
done; done; rm -f "$T"/cs_*
