#!/bin/bash
# warm.sh HOLD ROUNDS REPEATS: unchanged relinks of each input, main's build and this branch's at four 16-byte offsets of the code,
# each with a daemon of its own, REPEATS sets of fresh daemons. Run it under exclusive.sh.
D=$HOME/buster-fast-bench/6107-claude; R=$D/results/warm-$1; mkdir -p $R; cd $D
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; } > $R/state.txt
for r in $(seq $3); do for input in ${INPUTS:-synth_o hello thin synthcpp_o}; do
    d=$(mktemp -d /dev/shm/w6107.XXXX); pids=(); mapfile -t line < lines/$input; : > $d/arms
    for p in 16 32 48 64; do for b in base head; do
        ./$b-$p --daemon --socket $d/$b-$p.s 2>/dev/null & pids+=($!)
        { printf '%s\t%s\t%s' $b-$p $d/$b-$p.s ./$b-$p; printf '\t%s' "${line[@]}"; printf '\t-o\t%s\n' $d/$b-$p.out; } >> $d/arms
    done; done
    for p in 16 32 48 64; do for b in base head; do while [ ! -S $d/$b-$p.s ]; do sleep .01; done; done; done
    ./relink $d/arms $2 $1$r > $R/$input-$r.tsv 2>> $R/check.txt; echo "$input $r exit $?" >> $R/check.txt
    for p in 16 32 48 64; do for b in base head; do ./$b-$p --stop --socket $d/$b-$p.s; cmp $d/$b-$p.out $d/base-16.out >> $R/check.txt; done; done
    wait "${pids[@]}"; rm -r "${d:?}"
done; done
