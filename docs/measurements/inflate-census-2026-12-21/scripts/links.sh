#!/bin/bash
# Medians of results/link-INPUT-LANES.tsv by variant: links.sh results
for f in "$1"/link-*-*.tsv; do
    for v in none zl zg; do
        awk -v v=$v -v f=$(basename $f .tsv) '
        $2 == v && $3 == 0 { n++; for (i = 4; i <= NF; i++) a[i, n] = $i }
        function med(i,   j, k, t, b) { for (j = 1; j <= n; j++) b[j] = a[i, j]; for (j = 1; j <= n; j++) for (k = j + 1; k <= n; k++) if (b[k] < b[j]) { t = b[j]; b[j] = b[k]; b[k] = t } return b[int((n + 1) / 2)] }
        END { printf "%s\t%s\t%d\t%.3f\t%.3f\t%d\t%d\t%d\t%d\t%d\n", f, v, n, med(4) / 1e6, med(5), med(6), med(7), med(8), med(9), med(10) }' $f
    done
done
