#!/bin/bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Tie the traces and the order inside each locked hold to the original panel.
set -euo pipefail
export LC_ALL=C
q=../relink-qualification-7187-2027-01-01
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
(cd "$q" && sha256sum --quiet -c "$OLDPWD/trace/baseline/f9debacd24-raw.sha256")
for t in sites audit; do
    awk 'NR==1 || $1==0 || $1==1056' "$q/build/$t.tsv" | cmp - "trace/pins/$t-disputed.tsv"
done
awk 'NR==1 || ($1==0 && ($2==0 || $2==1056))' "$q/focus.tsv" | cmp - trace/pins/focus-disputed.tsv
awk 'NR==FNR { if(NR>1) need[$3]++; next } { n=split($2,a,"/"); if(a[n] in need) print }' \
   trace/pins/focus-disputed.tsv "$q/sources.sha256" | cmp - trace/pins/sources-disputed.sha256
cmp "$q/probes.sha256" trace/pins/probes.sha256
sort -k2 build/four.sha256 | cmp - <(sort -k2 trace/pins/target-images.sha256)
grep -E '  f0-(0|1056)$' checks/trace-lists.sha256 | cmp - trace/lists.sha256
printf '%s\n' 'DONE host-info' 'DONE cyc'{0..6} 'ALL_7_CYCLES_DONE' | cmp - checks/trace-run.log
for c in {0..6}; do
    h=trace/holds/cyc$c.log
    grep -Fxq 'Persistent 16 copy inodes verified preflight' "$h"
    grep -Fxq 'Postflight hashes and 16 persistent inodes verified' "$h"
    grep '^done ' "$h" >>"$tmp/order"
done
awk '$1=="original" && $3==0 {
    rel=($8<$9 ? "PS" : "SP")
    for(j=0;j<=1;j++) for(i=0;i<=1;i++) {
        id=(($8<$9)==(i==0)) ? 4 : 5
        a=(id==4 ? "t6p" : "t6s")
        printf "done p%d_r%02d_%s_%d rel=%s arm=%s copy=a%02dc%02d\n",1056*j,$6,a,i,rel,a,id,$7
    }
}' tables/pairs.tsv | cmp - "$tmp/order"
# Each baseline round includes the six-arm slots, untraced child counts
# and object lengths. The first six columns here must match the pair reader.
for pad in 0 1056; do
    awk -v p="$pad" '$1=="original" && $3==p {print $6,$7,$8,$9,$10,$11}' tables/pairs.tsv |
        cmp - <(awk 'NR>1 {print $2,$6,$7,$8,$10,$11}' trace/baseline/rounds-p"$pad"-*.tsv)
done
awk 'NR>1 {
    if($9!=$21 || $12 || $15 || $18 || $22 || $23 || $24 || $7!=$10+$13+$16+$19 || $8!=$11+$14+$17+$20) exit 1
} END { if(NR!=57) exit 1 }' trace/tables/rounds.tsv
bash elf.sh "$tmp" | cmp - tables/layout.tsv
bash events.sh | cmp - tables/events.tsv
awk -f sites.awk tables/layout.tsv tables/events.tsv trace/tables/fixed-sites.tsv | cmp - tables/sites.tsv
echo 'Joined all 112 launches to the archived order. Reconciled 2912 raw child event streams and 56 target pairs.'
