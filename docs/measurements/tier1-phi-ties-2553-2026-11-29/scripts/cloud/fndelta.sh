#!/usr/bin/env bash
# fndelta.sh A B PROGRAMS...: per function and tag, B's dynamic count minus A's, summed over PROGRAMS' tsv files.
a=$1; b=$2; shift 2
for side in $a $b; do for p in "$@"; do awk -F'\t' -v s=$side '$1!~/^#/ {print s"\t"$1"\t"$2"\t"$4}' $side/$p.tsv; done; done | awk -F'\t' -v A=$a '{k=$2"\t"$3; if ($1==A) x[k]+=$4; else y[k]+=$4; f[$2]=1} END{for (k in x) d[k]=y[k]-x[k]; for (k in y) d[k]=y[k]-x[k]; for (k in d) if (d[k]!=0) print d[k]"\t"k}' | sort -n
