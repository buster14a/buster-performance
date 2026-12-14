#!/bin/bash
# The record's derived tables from census.sh's lines: summary.txt (count.sh), list1-by-family.tsv (each family's
# reasons with their units over tests/, c-testsuite and musl: count, family, reason) and list1-by-unit.tsv (each list 1
# unit: corpus, family, reason, file). usage: tables.sh RECORD_DIRECTORY
set -euo pipefail
cd "$1"
bash scripts/count.sh results tests cts sqlite lua musl self > results/summary.txt
for c in tests cts musl self; do
    awk -F'\t' -v list1=1 -f scripts/families.awk results/census/$c.tsv | sed "s|^|$c\t|"
done > results/list1-by-unit.tsv
cut -f2,3 results/list1-by-unit.tsv | awk -F'\t' '{k = $1 "\t" $2; n[k]++} END {for (k in n) print n[k] "\t" k}' |
    LC_ALL=C sort -t "$(printf '\t')" -k2,2 -k1,1nr > results/list1-by-family.tsv
