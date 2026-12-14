#!/bin/bash
# summ.sh FILE...: mean user cycles and instructions per configuration of measure-compile reports
for f in "$@"; do
  echo "== $(basename $f)"
  grep "^run [0-9]* " "$f" | sed -E 's/^run [0-9]+ //' | awk -F': ' '{name=$1; n=split($2, p, ", "); c=0; i=0; for (k=1;k<=n;k++) { if (p[k] ~ / user cycles$/) {split(p[k], q, " "); c=q[1]} if (p[k] ~ / user instructions$/) {split(p[k], q, " "); i=q[1]} } C[name]+=c; I[name]+=i; N[name]++} END {for (x in C) printf "%-44s cycles %9.2fM  instr %9.2fM  n=%d\n", x, C[x]/N[x]/1e6, I[x]/N[x]/1e6, N[x]}' | sort
done
