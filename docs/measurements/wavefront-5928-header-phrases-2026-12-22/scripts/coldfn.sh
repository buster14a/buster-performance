#!/usr/bin/env bash
# benchpress side: coldfn.sh "BINS" CORPUS RUNS: user cycles by function over cold runs of the shipped drivers, arms in turn, in out/cf/BIN_CORPUS.txt (K cycles a run).
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; . scripts/corp.sh; mkdir -p out/cf; c="$2"; args_for "$c" "$T/cf_$c.o"; P=100003; R=$(( ($3 + 4) / 5 ))
for b in $1; do rm -f "$T/cf_$b".data.*; done
for r in 1 2 3 4 5; do for b in $1; do
  (cd "$RUNDIR"; taskset -c 2 perf record -q -e cycles:u -c $P -o "$T/cf_$b.data.$r" -- bash -c 'n=$1; shift; for ((i=0;i<n;i++)); do "$@" >/dev/null 2>&1; done' _ "$R" "$D/bin-$b/buster-wf-cc" "${ARGS[@]}") >/dev/null 2>&1
done; done
for b in $1; do for r in 1 2 3 4 5; do perf script -i "$T/cf_$b.data.$r" --comm buster-wf-cc -F ip,sym 2>/dev/null | awk 'NF>1{print $2}'; done | sort | uniq -c | awk -v k="$(awk -v p=$P -v r=$((R*5)) 'BEGIN{print p/r/1000}')" '{printf "%.1f %s\n", $1*k, $2}' | sort -rn > "out/cf/${b}_$c.txt"; echo "$c $b $(awk '{s+=$1} END{printf "%.0f K cycles", s}' "out/cf/${b}_$c.txt")"; done; rm -f "$T"/cf_*
