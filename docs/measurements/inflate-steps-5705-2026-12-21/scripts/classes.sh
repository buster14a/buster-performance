#!/bin/bash
# By group, size class and variant, from ab.sh's files: inflate.c's cycles, the median of the turns.
#   classes.sh TAG VARIANT...    group, class, streams, out bytes, then a variant's cycles, cycles a byte, cycles a stream
cd $(dirname $0)/../results || exit 1
tag=$1; shift
for v in "$@"; do
    for f in $tag-$v-*.tsv; do
        awk -F'\t' -v v=$v '$1 == "time" && $4 == "inflate.c" { print $2 "\t" $3 "\t" $5 "\t" $6 "\t" v "\t" $7 }' $f
    done
done | sort -t$'\t' -k1,1 -k2,2 -k5,5 -k6,6n | awk -F'\t' '
    { k = $1 "\t" $2 "\t" $3 "\t" $4 "\t" $5; n[k]++; c[k, n[k]] = $6; if (!(k in seen)) { seen[k] = 1; order[++count] = k } }
    END { for (i = 1; i <= count; i++) { k = order[i]; split(k, a, "\t"); m = c[k, int((n[k] + 1) / 2)]; if (a[3] > 0) printf "%s\t%d\t%.2f\t%.0f\n", k, m, m / a[4], m / a[3] } }'
