#!/bin/bash
# inner.sh ROUNDS NAME DIR ARGS... : under the lock, alternate before/after ROUNDS times, perf stat each run pinned to CPU 2.
# Appends "name compiler round duration_ns cycles_u cycles_k instructions_u" to results.tsv; checks the objects match.
D=~/buster-fast-bench/4371-claude
R=$1; N=$2; W=$3; shift 3
cd "$W"
{ echo "== $N $(date -Is) loadavg $(cat /proc/loadavg)"; ps -eo psr,pcpu,pid,etimes,user,comm --sort=-pcpu | head -6; } >> $D/system.log
for r in $(seq $R); do
  for c in $COMPILERS; do
    perf stat -x, -e duration_time,cycles:u,cycles:k,instructions:u -o $D/stat.tmp taskset -c 2 $D/compiler-$c "$@" -o $D/obj-$c.o > /dev/null 2>&1 || echo "FAIL $N $c" >> $D/results.tsv
    awk -F, -v n=$N -v c=$c -v r=$r '/duration_time/{d=$1} /cycles:u/{u=$1} /cycles:k/{k=$1} /instructions:u/{i=$1} END{print n"\t"c"\t"r"\t"d"\t"u"\t"k"\t"i}' $D/stat.tmp >> $D/results.tsv
  done
done
cmp -s $D/obj-before.o $D/obj-after.o && cmp -s $D/obj-before.o $D/obj-fix.o && echo "$N same" >> $D/objects.log || echo "$N DIFFER" >> $D/objects.log
readelf -p .comment $D/obj-after.o | grep -q "buster tape" && echo "$N tape" >> $D/objects.log || echo "$N NOT-TAPE" >> $D/objects.log
{ echo "-- after $N loadavg $(cat /proc/loadavg)"; } >> $D/system.log
