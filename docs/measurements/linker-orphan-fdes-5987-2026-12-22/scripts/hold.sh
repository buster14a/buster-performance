#!/bin/bash
# hold.sh INPUT MODE ROUNDS PAUSE_MS: one hold of interleaved, shuffled rounds of the eight binaries.
cd ~/buster-fast-bench/5987-claude || exit 2
mkdir -p results /dev/shm/5987-claude; r=results/$1.$2
{ date -Is; cat /proc/loadavg; } > $r.env
bin/linkbench lists/$1.$2.list 2 $3 $4 90 warm 5987 > $r.tsv 2> $r.err; rc=$?
echo "linkbench exit $rc" >> $r.err; cmp /dev/shm/5987-claude/fmain0.out /dev/shm/5987-claude/fhead0.out >> $r.err 2>&1; echo "same output: $?" >> $r.err
rm -rf /dev/shm/5987-claude; exit $rc
