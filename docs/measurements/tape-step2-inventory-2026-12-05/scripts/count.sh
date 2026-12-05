#!/bin/bash
# The tables of the inventory from census.sh's lines (results/census/CORPUS.tsv): per corpus, what the full pipeline
# does with each unit and which the tape path writes; then list 1 (the units the full pipeline compiles silently and
# the tape path leaves) by the tape path's first reason, and the census build's agreement on that reason.
# usage: count.sh RESULTS_DIR CORPUS...
set -euo pipefail
d=$1
shift
for c in "$@"; do
    t=$d/census/$c.tsv
    echo "## $c"
    awk -F'\t' '
        { n++; silent = ($2 == 0 && $3 == 0); prints = ($2 == 0 && $3 > 0); fails = ($2 != 0)
          s += silent; p += prints; f += fails
          tw += $6; tws += ($6 && silent); twp += ($6 && prints); twf += ($6 && fails)
          left += (silent && !$6); diff += !$10
          if (silent && !$6) { agree += ($11 == $7); nocensus += ($11 == "-") } }
        END { printf "units %d | the full pipeline: silent %d, prints (status 0) %d, exits nonzero %d\n", n, s, p, f
              printf "the tape path writes %d: of the silent %d, of the printing %d, of the failing %d\n", tw, tws, twp, twf
              printf "the default -c prints other bytes or exits otherwise than --no-tape -c: %d units\n", diff
              printf "list 1 (silent, left): %d; the census build gives the same first reason for %d (no census line: %d)\n", left, agree, nocensus }' $t
    echo "### list 1 by the first reason"
    awk -F'\t' '$2 == 0 && $3 == 0 && !$6 { print $7 }' $t | LC_ALL=C sort | uniq -c | LC_ALL=C sort -k1,1nr -k2
    echo
done
