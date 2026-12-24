#!/bin/bash
S=/tmp/claude-0/s/650234194550/scratchpad; D=$1
t(){ local best=999999; for i in 1 2 3; do a=$(date +%s%N); timeout 100 "$@" >/dev/null 2>$S/err || { echo -n " FAIL($(head -c80 $S/err))"; return; }; b=$((($(date +%s%N)-a)/10000)); [ $b -lt $best ] && best=$b; done; printf " %8.2f" $(echo "$best/100"|bc -l); }
for k in near far back same range pnear pfar pdesc pagain pzero prange; do for l in "" L; do
 printf "%-7s%-2s" $k $l; for n in 4000 8000; do python3 $S/gen.py $k $n $l > $S/t.c; t $D/buster-wf-cc -c $S/t.c -o $S/t.o; done; echo -n "  | opt"
 for n in 4000 8000; do python3 $S/gen.py $k $n $l > $S/t.c;  t $D/buster-wf-opt -O2 -c $S/t.c -o $S/t.o; done; echo; done; done
