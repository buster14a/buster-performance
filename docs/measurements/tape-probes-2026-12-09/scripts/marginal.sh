#!/usr/bin/env bash
# marginal.sh RESULTS.tsv: cycles and instructions an item between N and 4N (the slope), against the average
# at N less a 0.5 M start; growth above 1 says an item costs more in the larger unit.
grep -v '^#' "$1" | awk -F'\t' '
{
    kind = $1
    if (!(kind in n1)) { n1[kind] = $2; i1[kind] = $4; c1[kind] = $5; order[++count] = kind; left[kind] = $8 }
    else { n4[kind] = $2; i4[kind] = $4; c4[kind] = $5; if ($8 != "-") left[kind] = $8 }
}
END {
    printf "%-24s %8s %9s %9s %7s %9s %9s %7s  %s\n", "kind", "N", "cyc@N", "cyc slope", "growth", "ins@N", "ins slope", "growth", "left"
    for (k = 1; k <= count; k += 1)
    {
        kind = order[k]
        if (c1[kind] == "-" || c4[kind] == "-" || c4[kind] == "") { printf "%-24s failed\n", kind; continue }
        ca = (c1[kind] - 500000) / n1[kind]; cs = (c4[kind] - c1[kind]) / (n4[kind] - n1[kind])
        ia = (i1[kind] - 1000000) / n1[kind]; is = (i4[kind] - i1[kind]) / (n4[kind] - n1[kind])
        printf "%-24s %8d %9.1f %9.1f %7.2f %9.1f %9.1f %7.2f  %s\n", kind, n1[kind], ca, cs, (ca > 0 ? cs / ca : 0), ia, is, (ia > 0 ? is / ia : 0), (left[kind] == "-" ? "" : substr(left[kind], 1, 40))
    }
}'
