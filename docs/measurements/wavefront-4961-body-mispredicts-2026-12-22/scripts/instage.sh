#!/usr/bin/env bash
# benchpress side: instage.sh "BINS" "CORPORA" [ROUNDS]: INTERN, PP and stage-sum medians of several builds, rounds interleaved.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; R="${3:-3}"; mkdir -p out/fb
for c in $2; do
  for r in $(seq $R); do for b in $1; do scripts/stages.sh "$D/bin-$b/buster-wf" $c "$D/out/fb/i_${c}_${b}_$r.txt" >/dev/null 2>&1; done; done
  for b in $1; do
    awk -v c=$c -v b=$b '/^Pass 2/{nextfile} /^(INTERN|PP|SUM_STAGES)/{k=$1; a[k]=a[k]" "$2; i[k]=$3; m[k]=m[k]" "$6} END{printf "%s %-8s", c, b; split("INTERN PP SUM_STAGES",o," "); for(q=1;q<=3;q++){k=o[q]; n=split(a[k],x," "); asort(x); n2=split(m[k],y," "); asort(y); printf "  %s %.2f / %.2f / %.1f", k, x[int((n+1)/2)], i[k], y[int((n2+1)/2)]} print ""}' out/fb/i_${c}_${b}_*.txt
  done
done
