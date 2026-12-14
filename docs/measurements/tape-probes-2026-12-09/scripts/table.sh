#!/usr/bin/env bash
# table.sh RESULTS.tsv: one line a probe from run.sh's rows.
# kind, N, cycles an item at N and at 4N, their ratio (1.00 is linear), instructions an item at 4N,
# cycles a byte at 4N, the full pipeline's cycles over the path's at N, and why the path left the unit.
grep -v '^#' "$1" | awk -F'\t' '
{
    kind = $1
    if (!(kind in first))
    {
        first[kind] = $2; b1[kind] = $3; i1[kind] = $4; c1[kind] = $5; fc[kind] = $7; bail1[kind] = $8
        order[++count] = kind
    }
    else
    {
        n4[kind] = $2; b4[kind] = $3; i4[kind] = $4; c4[kind] = $5; bail4[kind] = $8
    }
}
END {
    printf "%-24s %8s %9s %9s %6s %9s %8s %7s  %s\n", "kind", "N", "cyc/N", "cyc/4N", "ratio", "ins/4N", "cyc/B", "full/x", "left"
    for (k = 1; k <= count; k += 1)
    {
        kind = order[k]
        a = (c1[kind] == "-" || c1[kind] == "") ? -1 : c1[kind] / first[kind]
        b = (c4[kind] == "-" || c4[kind] == "") ? -1 : c4[kind] / n4[kind]
        ratio = (a > 0 && b > 0) ? b / a : -1
        full = (fc[kind] == "-" || fc[kind] == "" || a <= 0) ? -1 : fc[kind] / c1[kind]
        left = bail4[kind] != "-" ? bail4[kind] : (bail1[kind] != "-" ? "(N) " bail1[kind] : "")
        printf "%-24s %8d %9.1f %9.1f %6.2f %9.1f %8.2f %7.2f  %s\n", kind, first[kind], a, b, ratio, (i4[kind] == "-" ? -1 : i4[kind] / n4[kind]), (b > 0 ? c4[kind] / b4[kind] : -1), full, left
    }
}'
