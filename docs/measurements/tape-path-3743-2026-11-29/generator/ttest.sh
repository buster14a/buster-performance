#!/bin/bash
# ttest.sh [GEN]: the generator's own programs (t/*.c) compiled by it and by clang -O0, their output and status compared.
cd "$(dirname "$0")"
gen=${1:-./gen-debug}
out=t-out
mkdir -p $out
fail=0
for f in t/*.c; do
  n=$(basename $f .c)
  clang -E -P -w $f -o $out/$n.i || { echo "$n: preprocess"; fail=1; continue; }
  $gen $out/$n.i -o $out/$n.o --quiet 2> $out/$n.err || { echo "$n: $(head -1 $out/$n.err)"; fail=1; continue; }
  clang $out/$n.o -o $out/$n.exe -lm 2> $out/$n.lerr || { echo "$n: link"; fail=1; continue; }
  $out/$n.exe > $out/$n.out 2>&1; s1=$?
  clang -O0 -w $f -o $out/$n.ref -lm && $out/$n.ref > $out/$n.refout 2>&1; s2=$?
  if cmp -s $out/$n.out $out/$n.refout && [ $s1 = $s2 ]; then echo "$n: same ($(wc -l < $out/$n.out) lines)"; else echo "$n: DIFFERENT"; fail=1; fi
done
exit $fail
