#!/bin/bash
# input.sh ORDER INPUT: one real input by the compilers in ORDER.
for c in $1; do
    echo "$c $2 0 $(taskset -c 2 ./compiler-$c benchmark-assembler --input inputs/$2.s 2>&1 | tail -1)" >> dn2/gate.txt
done
