#!/bin/bash
# usage: flt.sh "NAMES" SET -> exact page-fault counts and kernel cycles (p0 placement)
set -uo pipefail
D=~/buster-fast-bench/4961-session
for n in $1; do
  EV=page-faults,cycles:k,cycles:u $D/scripts/sweep_run.sh "$n-cc-p0" $2 7 | sed 's/M / /g' | awk '{ split($3,a,"="); split($4,b,"="); split($5,c,"="); printf "%s %s faults=%.0f kern=%.3fM user=%.3fM\n", $1, $2, a[2]*1e6, b[2], c[2] }'
done
