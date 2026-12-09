#!/bin/bash
# rep5.sh: prof5's samples summed per symbol for v1 and v2; the symbols whose sums differ most, and the totals.
cd /dev/shm/g2-4252/prof5 || exit 1
for name in v1-89f90651d v2-2abda1111; do
    for f in $name-*.data; do
        perf report -i $f --no-children --sort symbol -q --stdio -F sample,symbol 2>/dev/null | awk -v n=${name%%-*} '{ s=$1; $1=""; sub(/^ +/, ""); print n "\t" s "\t" $0 }'
    done
done > rep.tsv
awk -F'\t' '{ k=$3; if ($1=="v1") b[k]+=$2; else h[k]+=$2; all[k]=1 } END { for (k in all) { d=h[k]-b[k]; printf "%d\t%d\t%d\t%s\n", d, b[k], h[k], k } }' rep.tsv | sort -n -k1 | (head -12; echo ...; tail -15)
awk -F'\t' '{ if ($1=="v1") b+=$2; else h+=$2 } END { print "total", b, h, h-b }' rep.tsv
