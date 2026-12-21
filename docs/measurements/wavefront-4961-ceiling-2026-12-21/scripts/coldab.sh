#!/usr/bin/env bash
# benchpress side: coldab.sh BASE TREE RUNS CORPUS...: cold processes of the shipped driver, the two trees alternating run by run.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; B="$1"; N="$2"; R="$3"; shift 3
. scripts/corp.sh
for c in "$@"; do
  args_for "$c" "$T/ca_$c.o"
  ( cd "$RUNDIR"
    for b in $B $N; do taskset -c 2 "$D/bin-$b/buster-wf-cc" "${ARGS[@]}" >/dev/null 2>&1 || echo "$c $b exit $?"; : > "$T/ca_$b.txt"; done
    for ((i=0;i<R;i++)); do
      if ((i%2)); then o="$N $B"; else o="$B $N"; fi
      for b in $o; do perf stat -x, -e cycles:u,cycles:k,instructions:u,branch-misses:u,task-clock -o "$T/ca_1.txt" -- taskset -c 2 "$D/bin-$b/buster-wf-cc" "${ARGS[@]}" >/dev/null 2>&1; awk -F, '/^[0-9]/{printf "%s ", $1} END{print ""}' "$T/ca_1.txt" >> "$T/ca_$b.txt"; done
    done )
  for b in $B $N; do echo "$c $b $(for k in 1 2 3 4 5; do awk -v k=$k '{print $k}' "$T/ca_$b.txt" | sort -n | awk '{a[NR]=$1} END{printf "%s ", a[int((NR+1)/2)]}'; done)"; done
  rm -f "$T"/ca_*
done | awk '{k=$1; u=$3/1e6; s=$4/1e6; t=u+s; if (k==pk) printf "%-7s %-6s user %.3f kernel %.3f total %.3f Mcyc  insns %.3f M  misses %.1f K  %.3f ms   total ratio %.4f\n", k,$2,u,s,t,$5/1e6,$6/1e3,$7,t/pt; else printf "%-7s %-6s user %.3f kernel %.3f total %.3f Mcyc  insns %.3f M  misses %.1f K  %.3f ms\n", k,$2,u,s,t,$5/1e6,$6/1e3,$7; pk=k; pt=t}'
