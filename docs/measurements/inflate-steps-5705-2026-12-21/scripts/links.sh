#!/bin/bash
# Medians of results/link-INPUT-LANES.tsv by arm: links.sh results
# file, arm, links, wall ms, task ms, user cycles, kernel cycles, user instructions, user branch misses, page faults
for f in "$1"/link-*-*.tsv; do
    for a in base-none head-none base-zl head-zl; do
        awk -v a=$a -v f=$(basename $f .tsv) '
        $2 == a && $3 == 0 { n++; for (i = 4; i <= NF; i++) v[i, n] = $i }
        function med(i,   j, k, t, b) { for (j = 1; j <= n; j++) b[j] = v[i, j]; for (j = 1; j <= n; j++) for (k = j + 1; k <= n; k++) if (b[k] < b[j]) { t = b[j]; b[j] = b[k]; b[k] = t } return b[int((n + 1) / 2)] }
        END { printf "%s\t%s\t%d\t%.3f\t%.3f\t%d\t%d\t%d\t%d\t%d\n", f, a, n, med(4) / 1e6, med(5), med(6), med(7), med(8), med(9), med(10) }' $f
    done
done
