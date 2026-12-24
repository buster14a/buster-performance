#!/bin/bash
# Base and head interleaved: base head head base, for -O0 (0) and -O2 (2); cycles and instructions of the user part on CPU 2.
cd "$(dirname "$0")"; out=rt.csv; : > $out
want=$(./sh-base-2 :memory: < w.sql | md5sum)
for r in $(seq 1 ${1:-8}); do for o in 0 2; do for v in base head head base; do
  got=$(taskset -c 2 perf stat -x, -e cycles:u,instructions:u -o p.txt ./sh-$v-$o :memory: < w.sql | md5sum); [ "$got" = "$want" ] || { echo "wrong output $v $o"; exit 1; }
  echo "$r,$v,$o,$(grep cycles:u p.txt | cut -d, -f1),$(grep instructions:u p.txt | cut -d, -f1)" >> $out
done; done; done
