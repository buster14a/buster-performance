#!/bin/bash
# usage: cyc.sh "NAME1 NAME2 ..." "sq sh rad ..." [REPS] -> cold user cycles/instr/L1I/bmiss per name: 3 placements and their mean
set -uo pipefail
D=~/buster-fast-bench/4961-session
NAMES="$1"; SETS="${2:-sq}"; R="${3:-15}"
cat /proc/loadavg
for s in $SETS; do
  for n in $NAMES; do
    $D/scripts/sweep_run.sh "$n-cc-p0 $n-cc-p1040 $n-cc-p2096" $s $R | awk -v n="$n" -v s="$s" '{ for (i=3;i<=NF;i++) { split($i,a,"="); v=a[2]; sub(/M$/,"",v); sum[a[1]]+=v; vals[a[1]]=vals[a[1]] " " v } } END { printf "%-6s %-10s cyc=%.3fM [%s ] ins=%.3fM l1i=%.0fK bmiss=%.1fK\n", s, n, sum["cycles:u"]/3, vals["cycles:u"], sum["instructions:u"]/3, sum["L1-icache-load-misses:u"]/3*1000, sum["branch-misses:u"]/3*1000 }'
  done
done
