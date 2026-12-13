#!/bin/sh
# #4820 variants, one lock hold: 11 interleaved rounds of sqlite3.c's gcc -O2 assembly on CPU 2, objects compared.
D="$HOME/buster-fast-bench/4820-claude"
OUT="$D/results2"
rm -rf "$OUT"; mkdir -p "$OUT"
S="$D/sqlite3-gcc-O2.s"
for rep in 1 2 3 4 5 6 7 8 9 10 11; do
  for t in base masked v2 v3; do
    perf stat -x, -e instructions:u,cycles:u,task-clock -o "$OUT/$t-$rep.perf" -- taskset -c 2 "$D/compiler-$t" assemble -o "$OUT/sqlite3-$t.o" "$S" || echo "FAIL $t $rep"
  done
done
for t in masked v2 v3; do
  cmp -s "$OUT/sqlite3-base.o" "$OUT/sqlite3-$t.o" && echo "same object $t" || echo "DIFFERENT object $t"
done
echo MEASURE_DONE
