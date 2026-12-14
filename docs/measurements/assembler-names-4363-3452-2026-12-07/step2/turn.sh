#!/bin/bash
# turn.sh ORDER WORKLOAD...: each workload at every size by the compilers in ORDER.
order=$1; shift
for w in "$@"; do
    for n in 1 4 16 64 256 1024 2048; do
        for c in $order; do
            echo "$c $w $n $(taskset -c 2 ./compiler-$c benchmark-assembler --workload $w --functions $n 2>&1 | tail -1)" >> dn2/gate.txt
        done
    done
done
