#!/bin/bash
# whole.sh HOLD ROUNDS_ONE ROUNDS_DEFAULT: ordinary links without a daemon, main's build and this branch's at four offsets of the code, shuffled every round,
# every arm of a round writing one of the round's output files in turn: one pinned lane, then default lanes. Under exclusive.sh.
D=$HOME/buster-fast-bench/6107-claude; R=$D/results/whole-$1; O=/dev/shm/6107-claude; mkdir -p $R $O; cd $D
{ cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -5; } > $R/state.txt
run() { # INPUT CPU LANES ROUNDS
    local p b; mapfile -t line < lines/$1
    for p in 16 32 48 64; do for b in base head; do
        printf '%s\t%s\t-\t%s' $b-$p $2 $D/$b-$p; [ $3 = one ] && printf '\t--lanes\t1'; printf '\t%s' --time -o "@$O" "${line[@]}"; printf '\n'
    done; done > $R/$1-$3.list
    taskset -c 0-15 ./gate6 $R/$1-$3.list 2 $4 $R/$1-$3.raw.tsv > $R/$1-$3.tsv 2>> $R/check.txt; echo "$1 $3 exit $?" >> $R/check.txt; rm -f $O/*; gzip -f $R/$1-$3.raw.tsv; rm $R/$1-$3.list
}
for input in ${INPUTS:-synth_o hello synthcpp_o}; do run $input 2 one $2; run $input all default $3; done
rm -rf $O
