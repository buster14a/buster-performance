#!/bin/bash
# usage: tot.sh "NAME1 NAME2 ..." "sq sh rad radbin lnk ..." [REPS] -> cold user+kernel cycles, faults: mean over the 3 placements
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAMES="$1"; SETS="${2:-sq}"; R="${3:-15}"
cat /proc/loadavg
for s in $SETS; do
  for n in $NAMES; do
    EV=cycles:u,cycles:k,page-faults,instructions:u $D/scripts/sweep_run.sh "$n-cc-p0 $n-cc-p1040 $n-cc-p2096" $s $R | awk -v n="$n" -v s="$s" '{ for (i=3;i<=NF;i++) { split($i,a,"="); v=a[2]; sub(/M$/,"",v); sum[a[1]]+=v; vals[a[1]]=vals[a[1]] " " v } } END { u=sum["cycles:u"]/3; k=sum["cycles:k"]/3; printf "%-7s %-8s user=%.3fM kern=%.3fM total=%.3fM [u:%s ] faults=%.0f ins=%.3fM\n", s, n, u, k, u+k, vals["cycles:u"], sum["page-faults"]/3*1e6, sum["instructions:u"]/3 }'
  done
done
