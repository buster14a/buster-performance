#!/bin/bash
# hold.sh INPUT HOLD ROUNDS PAUSE_MS: one hold of at most 110 s of timed links over warm outputs.
D=$HOME/buster-fast-bench/5845-claude; cd $D || exit 2; r=results/$1.h$2
mkdir -p /dev/shm/5845-claude
snap() { echo "== $1 $(date -Is)"; cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; grep -E '^(compact_stall|thp_fault_fallback) ' /proc/vmstat; }
snap before > $r.env
bin/linkbench lists/$1.list 3 $3 $4 65 warm $((5845 + $2)) > $r.tsv 2> $r.err; rc=$?; echo "linkbench exit $rc" >> $r.err
(cd /dev/shm/5845-claude && sha256sum ${1%_*}-*.out && for f in ${1%_*}-*.out; do ./$f | sha256sum; done) > $r.outputs
snap after >> $r.env; rm -rf /dev/shm/5845-claude; exit $rc
