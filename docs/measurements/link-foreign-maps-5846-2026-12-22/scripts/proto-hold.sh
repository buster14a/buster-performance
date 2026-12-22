#!/bin/bash
# One hold: the prototype's pooling in whole links of the 512 C objects and of buster's own, against the default options
# and the current pass, interleaved (buster#5846). Run it under exclusive.sh.
set -u
D=$HOME/buster-fast-bench/5846-claude
P=$D/proto/build/buster-ld
for input in synth_o buster_self; do
    R=$D/results/proto-$input; O=/dev/shm/5846-claude/$input
    mkdir -p $R $O
    for m in 1t mt; do
        # The prototype's own executable for every row, so that nothing but the options and the variable differs.
        default=$(grep '^default	' $D/results/$input/$m.list | sed "s|$D/tree/build/buster-ld|$P|")
        { echo "$default"; echo "$default" | sed 's|\t--time\t|\t--time\t--dedup-unwind\t|; s|^default|dedup|'; echo "$default" | sed 's|^default\t\([^\t]*\)\t-|pooled\t\1\tBUSTER_PROTO=1|'; } > $R/$m.list
    done
    $D/steps $R/1t.list 1 31 $R/1t.raw.tsv > $R/1t.tsv 2> $R/1t.err; echo "$input 1t exit $?"
    $D/steps $R/mt.list 2 41 $R/mt.raw.tsv > $R/mt.tsv 2> $R/mt.err; echo "$input mt exit $?"
    rm -f $O/one.out
done
