#!/bin/bash
cd /home/user/corpus-work/w
printf "%-11s" script; for b in "$@"; do printf " %14s" $b; done; echo
for sc in arithmetic calls tables strings closures; do printf "%-11s" $sc; for b in "$@"; do printf " %14s" $(grep -h "^summary\|^totals" cg-$sc-$b.out 2>/dev/null | head -1 | awk '{print $2}'); done; echo; done
printf "%-11s" lua-sum; for b in "$@"; do t=0; for sc in arithmetic calls tables strings closures; do v=$(grep -h "^summary\|^totals" cg-$sc-$b.out 2>/dev/null | head -1 | awk '{print $2}'); t=$((t + ${v:-0})); done; printf " %14s" $t; done; echo
printf "%-11s" speedtest1; for b in "$@"; do printf " %14s" $(grep -h "^summary\|^totals" cgi-st-$b.out 2>/dev/null | head -1 | awk '{print $2}'); done; echo
