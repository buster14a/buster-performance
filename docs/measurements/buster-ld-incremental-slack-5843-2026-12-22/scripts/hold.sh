#!/bin/bash
# Inside a hold. ab TAG LIST:ROUNDS...: the plain links' interleaved A/B. grow INPUT...: #4610's daemon rows, both arms.
D=$HOME/buster-fast-bench/5843-claude; cd $D; mkdir -p results/ab results/base results/head logs /dev/shm/5843-claude
state() { cat /proc/loadavg; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; }
what=$1; shift; tag=$1
state > logs/$what.$tag.before
if [ $what = ab ]; then
  shift; for l in "$@"; do bin/linkbench lists/ab.${l%:*}.list 2 ${l#*:} 1 100 > results/ab/${l%:*}.$tag.tsv 2> logs/ab.${l%:*}.$tag.err; rm -f /dev/shm/5843-claude/ab.*; done
else
  for i in "$@"; do for a in base head; do echo "== $a"; python3 scripts/bench-daemon.py --workloads $i --skip-bald --skip-sock --bld bin/buster-ld-$a --ldc bin/buster-ldc-$a --compiler-base $D/bin/compiler-base --mutate-py scripts/mutate_obj.py --results-dir results/$a; done; done
fi
state > logs/$what.$tag.after
