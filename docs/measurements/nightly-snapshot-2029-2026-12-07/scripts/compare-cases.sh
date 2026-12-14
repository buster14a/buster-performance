#!/bin/bash
# compare-cases.sh BEFORE AFTER INVENTORY: each case's command time (process_elapsed_ns) in two extracted campaign block
# artifacts (directories holding state/blocks/BLOCK/attempts/ATTEMPT/CASE.result.json), after/before, with its step.
set -u
before=$1
after=$2
inventory=$3
for f in $(find "$after/state" -name "c*.result.json" | sort); do
    c=$(basename "$f" .result.json)
    g=$(find "$before/state" -name "$c.result.json" | head -1)
    t7=$(jq -r '.record.process_elapsed_ns/1e9' "$f")
    s7=$(jq -r '.record.status' "$f")
    t5=nan
    [ -n "$g" ] && t5=$(jq -r '.record.process_elapsed_ns/1e9' "$g")
    step=$(awk -F'\t' -v c="$c" '$3==c {print $4}' "$inventory")
    ratio=$(echo "$t7 $t5" | awk '{ if ($2 > 0) printf "%.2f", $1/$2; else print "nan" }')
    printf "%s before=%.1f after=%.1f ratio=%s status=%s %s\n" "$c" "$t5" "$t7" "$ratio" "$s7" "$step"
done
