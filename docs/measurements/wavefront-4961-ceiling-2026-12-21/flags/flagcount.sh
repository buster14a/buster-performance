#!/usr/bin/env bash
# benchpress side: flagcount.sh RUNS "CORPORA" NAME...: cold counters of the builds in flags/, the first NAME the base; runs rotate over the builds.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; r="$1"; cs="$2"; shift 2
. scripts/corp.sh
for c in $cs; do
  args_for "$c" "$T/fc_$c.o"
  ( cd "$RUNDIR"; for b in "$@"; do taskset -c 2 "$D/flags/$b" "${ARGS[@]}" >/dev/null 2>&1 || echo "$c $b exit $?"; [ "$RUNDIR" = "$T" ] && echo "$c $b $(sha256sum < "$T/fc_$c.o" | cut -c1-12)" >> "$T/fc.sum"; : > "$T/fc_$b.txt"; done
    for ((i=0;i<r;i++)); do for b in "$@"; do perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u -o "$T/fc1.txt" -- taskset -c 2 "$D/flags/$b" "${ARGS[@]}" >/dev/null 2>&1; awk -F, '/^[0-9]/{printf "%s ", $1} END{print ""}' "$T/fc1.txt" >> "$T/fc_$b.txt"; done; done )
  for b in "$@"; do echo "$c $b $(for k in 1 2 3 4; do awk -v k=$k '{print $k}' "$T/fc_$b.txt" | sort -n | awk '{a[NR]=$1} END{printf "%s ", a[int((NR+1)/2)]}'; done) $(stat -c %s "$D/flags/$b")"; done
done | awk '{if ($3=="exit") {print; next} u=$3/1e6; t=u+$4/1e6; if ($1!=pc) {bu=u; bi=$5; bm=$6; pc=$1} printf "%-7s %-12s user %8.3f M (%.4f)  insns %.4f  misses %.4f   binary %d K\n", $1,$2,u,u/bu,$5/bi,$6/bm,$7/1024}'
sort "$T/fc.sum" | awk '{print $1, $3}' | sort | uniq -c
rm -f "$T"/fc*
