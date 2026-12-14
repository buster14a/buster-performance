#!/bin/bash
# run.sh COMPILER FIRST LAST: the tests each mutant survives (none: killed by the first failing test).
c=$1; list=$(dirname $0)/mutants.txt
for ((m = $2; m <= $3; m++)); do
    killer=
    for t in test-ir test-ir-simd test-ir-metamorphic test-ir-optimize; do
        if ! BUSTER_MUTANT=$m timeout 120 $c $t > /dev/null 2>&1; then killer=$t; break; fi
    done
    echo "$m ${killer:-SURVIVED} $(grep "^$m " $list | cut -d' ' -f2-)"
done
