#!/bin/bash
# rep4.sh: sum samples per symbol over the 5 runs for base and head; print the symbols whose sums differ most.
cd /dev/shm/g2-4252/bin4 || exit 1
for name in base head; do
    for r in 1 2 3 4 5; do
        perf report -i $name-$r.data --no-children --sort symbol -q --stdio -F overhead,sample,symbol 2>/dev/null | awk -v n=$name '{ s=$2; $1=""; $2=""; sub(/^ +/, ""); print n "\t" s "\t" $0 }'
    done
done > /dev/shm/g2-4252/bin4/rep.tsv
awk -F'\t' '{ k=$3; if ($1=="base") b[k]+=$2; else h[k]+=$2; all[k]=1 } END { for (k in all) { d=h[k]-b[k]; printf "%d\t%d\t%d\t%s\n", d, b[k], h[k], k } }' /dev/shm/g2-4252/bin4/rep.tsv | sort -n -k1 | (head -15; echo ...; tail -25)
awk -F'\t' '{ if ($1=="base") b+=$2; else h+=$2 } END { print "total", b, h, h-b }' /dev/shm/g2-4252/bin4/rep.tsv
