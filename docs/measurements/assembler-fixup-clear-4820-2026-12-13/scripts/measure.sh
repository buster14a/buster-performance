#!/bin/sh
# #4820, run under one lock hold (about a minute): main's and the change's Release compilers, interleaved, on CPU 2.
D="$HOME/buster-fast-bench/4820-claude"
OUT="$D/results"
rm -rf "$OUT"; mkdir -p "$OUT"
S="$D/sqlite3-gcc-O2.s"
for rep in 1 2 3 4 5 6 7 8 9 10 11; do
  for t in base fix; do
    perf stat -x, -e instructions:u,cycles:u,task-clock -o "$OUT/assemble-$t-$rep.perf" -- taskset -c 2 "$D/$t/build/compiler" assemble -o "$OUT/sqlite3-$t.o" "$S" || echo "FAIL assemble $t $rep"
  done
done
cmp -s "$OUT/sqlite3-base.o" "$OUT/sqlite3-fix.o" && echo "same object sqlite3" || echo "DIFFERENT object sqlite3"
echo "relocations: $(readelf -rW "$OUT/sqlite3-fix.o" | grep -c R_X86_64)"
for t in base fix; do
  taskset -c 2 "$D/$t/build/compiler" benchmark-assembler > "$OUT/bench-default-$t.txt" 2>&1 || echo "FAIL bench default $t"
  taskset -c 2 "$D/$t/build/compiler" benchmark-assembler --input "$S" > "$OUT/bench-sqlite3-$t.txt" 2>&1 || echo "FAIL bench sqlite3 $t"
done
for t in base fix; do
  taskset -c 2 "$D/$t/build/compiler" benchmark-assembler > "$OUT/bench-default-$t-2.txt" 2>&1 || echo "FAIL bench default $t 2"
  taskset -c 2 "$D/$t/build/compiler" benchmark-assembler --input "$S" > "$OUT/bench-sqlite3-$t-2.txt" 2>&1 || echo "FAIL bench sqlite3 $t 2"
done
echo MEASURE_DONE
