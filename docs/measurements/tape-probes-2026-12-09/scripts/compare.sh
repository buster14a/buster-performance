#!/usr/bin/env bash
# compare.sh BASE.tsv OTHER.tsv: cycles an item (the slope between N and 4N) in OTHER over BASE, and OTHER's leaves
join -t $'\t' <(grep -v '^#' "$1" | awk -F'\t' '{ k = $1; if (k in n) print k "\t" ($5 - c[k]) / ($2 - n[k]) "\t" ($4 - i[k]) / ($2 - n[k]); else { n[k] = $2; c[k] = $5; i[k] = $4 } }' | sort) \
              <(grep -v '^#' "$2" | awk -F'\t' '{ k = $1; if (k in n) print k "\t" ($5 - c[k]) / ($2 - n[k]) "\t" ($4 - i[k]) / ($2 - n[k]) "\t" f[k] / c[k] "\t" $8; else { n[k] = $2; c[k] = $5; i[k] = $4; f[k] = $7 } }' | sort) |
    awk -F'\t' '{ printf "%-24s %9.1f %9.1f %6.2f %9.1f %9.1f %6.2f %6.2f  %s\n", $1, $2, $4, ($2 > 0 ? $4 / $2 : 0), $3, $5, ($3 > 0 ? $5 / $3 : 0), $6, ($7 == "-" ? "" : substr($7, 1, 60)) }' | sort -k4 -n -r
