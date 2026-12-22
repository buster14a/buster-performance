#!/usr/bin/env bash
# benchpress side: fbstage.sh "BINS" "CORPORA" [ROUNDS]: FUNC_BODY and stage-sum medians (M cycles, M instructions, K misses) of several builds, rounds interleaved.
D="$HOME/buster-fast-bench/4961-ceiling-claude"; cd "$D"; R="${3:-3}"; mkdir -p out/fb
for c in $2; do
  for r in $(seq $R); do for b in $1; do scripts/stages.sh "$D/bin-$b/buster-wf" $c "$D/out/fb/${c}_${b}_$r.txt" >/dev/null 2>&1; done; done
  for b in $1; do
    awk -v c=$c -v b=$b '/^Pass 2/{nextfile} /^(FUNC_BODY|SUM_STAGES)/{k=$1; a[k]=a[k]" "$2; i[k]=$3; m[k]=m[k]" "$6} END{for(k in a){n=split(a[k],x," "); asort(x); n2=split(m[k],y," "); asort(y); printf "%s %-14s %-10s cyc %7.2f  insn %7.2f  miss %6.1f\n", c, b, k, x[int((n+1)/2)], i[k], y[int((n2+1)/2)]}}' out/fb/${c}_${b}_*.txt | sort -k3
  done
done
