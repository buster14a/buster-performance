#!/bin/bash
# inner4.sh ROUNDS NAME DIR ARGS... : every placement of before and fix, in turn, ROUNDS times; perf stat pinned to CPU 2.
D=~/buster-fast-bench/4371-claude
R=$1; N=$2; W=$3; shift 3
cd "$W"
{ echo "== $N $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } >> $D/run4/system.log
for r in $(seq $R); do
  for s in 0 16 32 48 64 80 96 112; do
    for c in before fix; do
      perf stat -x, -e cycles:u,cycles:k,instructions:u -o $D/stat4.tmp taskset -c 2 $D/shifts-$c/compiler-$s "$@" -o $D/obj4-$c-$s.o > /dev/null 2>&1 || echo "FAIL $N $c $s" >> $D/run4/results.tsv
      awk -F, -v n=$N -v c=$c -v s=$s -v r=$r '/cycles:u/{u=$1} /cycles:k/{k=$1} /instructions:u/{i=$1} END{print n"\t"c"\t"s"\t"r"\t"u"\t"k"\t"i}' $D/stat4.tmp >> $D/run4/results.tsv
    done
  done
done
same=yes; for o in $D/obj4-*-*.o; do cmp -s $D/obj4-before-0.o $o || same=no; done; echo "$N same=$same" >> $D/run4/objects.log
rm -f $D/obj4-*.o
echo "-- after $N loadavg $(cat /proc/loadavg)" >> $D/run4/system.log
