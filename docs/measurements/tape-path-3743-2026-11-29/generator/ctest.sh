#!/bin/bash
# ctest.sh [GEN] [WINDOW]: every c-testsuite single-exec test preprocessed by clang, compiled by the generator, linked
# by clang, run and compared with its expected output. Prints the failures by kind and a summary.
cd "$(dirname "$0")"
gen=${1:-./gen-debug}
window=${2:-0}
T=/home/user/work/c-testsuite/tests/single-exec
out=ct-out
mkdir -p $out
pass=0; bail=0; link=0; run=0; total=0
: > $out/bails.txt; : > $out/fails.txt
for src in $T/*.c; do
  n=$(basename $src .c)
  total=$((total+1))
  if ! clang -E -P -w $src -o $out/$n.i 2>/dev/null; then echo "$n preprocess" >> $out/fails.txt; continue; fi
  if ! timeout 10 $gen $out/$n.i -o $out/$n.o --window $window --quiet 2> $out/$n.err; then
    bail=$((bail+1)); echo "$n $(head -1 $out/$n.err)" >> $out/bails.txt; continue
  fi
  if ! clang $out/$n.o -o $out/$n.exe -lm 2> $out/$n.lerr; then link=$((link+1)); echo "$n link $(head -1 $out/$n.lerr)" >> $out/fails.txt; continue; fi
  timeout 10 $out/$n.exe > $out/$n.out 2>/dev/null; status=$?
  if [ $status -ne 0 ] || ! cmp -s $out/$n.out $src.expected; then run=$((run+1)); echo "$n run status=$status" >> $out/fails.txt; continue; fi
  pass=$((pass+1))
done
echo "total $total pass $pass bail $bail link $link run $run"
sed 's/^[0-9]* //' $out/bails.txt | sort | uniq -c | sort -rn | head -40
cat $out/fails.txt | head -40
