#!/usr/bin/env bash
# Counts the defect classes of results/classes.tsv, checks that every classified number is in results/issues.tsv,
# and prints the issues of that search that have no class (performance work, designs, plans, fix issues that restate
# a classified defect), so a reader can check that no defect was left out.
set -euo pipefail
here=$(cd -- "$(dirname -- "$0")/.." && pwd)
total=0
while IFS=$'\t' read -r class numbers; do
    count=0
    for number in $numbers; do
        grep -q "^$number	" "$here/results/issues.tsv" || { printf 'not in the search: %s\n' "$number" >&2; exit 1; }
        count=$((count + 1))
    done
    printf '%s\t%d\n' "$class" "$count"
    total=$((total + count))
done < "$here/results/classes.tsv"
printf 'total\t%d\n' "$total"
printf '\nunclassified:\n'
classified=$(cut -f2 "$here/results/classes.tsv" | tr ' ' '\n' | sort -u)
while IFS=$'\t' read -r number state title; do
    printf '%s\n' "$classified" | grep -qx "$number" || printf '%s\t%s\t%s\n' "$number" "$state" "$title"
done < "$here/results/issues.tsv"
