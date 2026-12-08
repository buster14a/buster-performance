#!/bin/bash
# run.sh COMPILER FIRST LAST: the test that kills each mutant (SURVIVED: none of them does), run from the tree's root.
c=$1; list=$(dirname "$0")/mutants.txt
for ((m = $2; m <= $3; m++)); do
    killer=
    for t in test-ir test-ir-simd test-ir-metamorphic test-ir-optimize; do
        BUSTER_MUTANT=$m timeout 300 "$c" $t > /dev/null 2>&1; e=$?
        if [ $e -ne 0 ]; then killer="$t (exit $e)"; break; fi
    done
    echo "$m ${killer:-SURVIVED} $(grep "^$m " "$list" | cut -d' ' -f2-)"
done
