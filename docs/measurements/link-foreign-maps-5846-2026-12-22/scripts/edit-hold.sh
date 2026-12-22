#!/bin/bash
# One hold: relinks of the 512 C objects through the daemon after one object's equal-size edit, with the default options
# and with both steps on (buster#5846). Run it under exclusive.sh.
set -u
D=$HOME/buster-fast-bench/5846-claude
B=$D/tree/build/buster-ld
O=/dev/shm/5846-claude/edit
R=$D/results/edit
mkdir -p $O $R
cp $D/inputs/synth_o/s7.o $O/a.o
export BUSTER_LD_SOCKET=$O/s.sock
$B --daemon > $R/daemon.log 2>&1 & pid=$!
for i in $(seq 50); do [ -S $BUSTER_LD_SOCKET ] && break; sleep 0.05; done
line=$(sed -n 's/^default\tall\t-\t[^\t]*\t--time\t//p' $D/results/synth_o/mt.list | tr '\t' ' ' | sed "s|-o [^ ]*/one.out||; s|$D/inputs/synth_o/s7.o|$O/s7.o|")
{
for edit in b s; do
    for option in "" "--dedup-unwind" "--merge-strings" "--merge-strings --dedup-unwind"; do
        cp $O/a.o $O/s7.o
        n=21; [ -n "$option" ] && n=11
        echo "edit=s7$edit options='${option:-default}' $($D/edits $B $O/s7.o $O/a.o $D/inputs/edit/s7$edit.o $n $option $line -o $O/out)"
        env -u BUSTER_LD_SOCKET $B $option $line -o $O/fresh && cmp $O/out $O/fresh && echo "  the last output is a fresh link's"
    done
done
} > $R/edit.txt 2>&1
$B --stop; wait $pid
rm -f $O/*
