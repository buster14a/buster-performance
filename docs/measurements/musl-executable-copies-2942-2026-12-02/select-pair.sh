#!/bin/bash
set -euo pipefail
run=$1
[[ $(cat "$run/status") == 0 ]]
for slot in 0 1 2 3 4; do
    counts=$(awk -F, '$3 == "cycles:k" { print $1 }' "$run"/natural-*-$slot.csv | sort -n)
    printf '%s\t%s\n' "$slot" "$(printf '%s\n' "$counts" | awk 'NR == 5 { a = $1 } NR == 6 { b = $1 } END { if (NR != 10) exit 1; printf "%.1f\n", (a+b)/2 }')"
done | sort -k2,2n -k1,1n
