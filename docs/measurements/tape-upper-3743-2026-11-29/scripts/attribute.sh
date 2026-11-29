#!/bin/bash
# attribute.sh LOG HARNESS...: the seeds that differ in LOG (variants.sh's rows) run again with each harness.
W=$(cd "$(dirname "$0")" && pwd)
log=$1; shift
for s in $(grep "^seed" "$W/results/$log" | cut -d: -f1 | cut -d" " -f2); do
    "$W/variants.sh" $s 1 "$@" | grep -v "^total"
done
