#!/bin/bash
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; cd ${1:-$S/repro}; mkdir -p x
for f in *.c; do n=${f%.c}; echo "== $n"
  clang -std=gnu17 -O0 -w $f -o x/clang -lm 2>x/log && echo "clang     $(timeout 5 x/clang 2>&1 | tr '\n' ';')" || echo "clang     refused: $(grep -m1 error x/log | cut -c1-110)"
  gcc-14 -std=gnu17 -O0 -w $f -o x/gcc -lm 2>x/log && echo "gcc       $(timeout 5 x/gcc 2>&1 | tr '\n' ';')" || echo "gcc       refused: $(grep -m1 error x/log | cut -c1-110)"
  for l in O0 O3; do $S/bin/ftlc -std=gnu17 -$l -w $f -o x/f 2>x/log; r=$?; if [ $r -eq 0 ]; then o=$(timeout 5 x/f 2>&1 | tr '\n' ';'); echo "ftlc $l   $o"; else echo "ftlc $l   refused($r): $(grep -m1 error x/log | cut -c1-110)"; fi; done
  $B/buster-wf-cc -w -c $f -o x/b.o 2>x/log && clang -no-pie x/b.o -o x/b -lm 2>>x/log && echo "buster O0 $(timeout 5 x/b 2>&1 | tr '\n' ';')" || echo "buster O0 refused: $(grep -m1 error x/log | sed 's/.*): //' | cut -c1-110)"
  $B/buster-wf-opt --wf-opt -O2 -w -c $f -o x/b.o 2>x/log && clang -no-pie x/b.o -o x/b -lm 2>>x/log && echo "buster O2 $(timeout 5 x/b 2>&1 | tr '\n' ';')" || echo "buster O2 refused: $(grep -m1 error x/log | sed 's/.*): //' | cut -c1-110)"
done
