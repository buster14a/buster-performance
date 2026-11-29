#!/bin/bash
# run.sh FIRST COUNT [GEN] [small]: programs of seeds FIRST.. compiled by the generator and by clang -O0 -fwrapv, run, compared.
cd "$(dirname "$0")"
first=$1; count=$2; gen=${3:-../gen-release}; small=$4
mkdir -p out
same=0; bail=0; bad=0; invalid=0
for ((s = first; s < first + count; s++)); do
  python3 fuzz.py $s $small > out/p$s.c
  if ! clang -O0 -fwrapv -w out/p$s.c -o out/p$s.ref -lm 2> out/p$s.cerr; then invalid=$((invalid+1)); continue; fi
  timeout 10 out/p$s.ref > out/p$s.refout 2>&1; rs=$?
  if [ $rs -ne 0 ]; then invalid=$((invalid+1)); rm -f out/p$s.*; continue; fi
  # A program the sanitizer finds undefined behaviour in tests nothing.
  if ! clang -O0 -fwrapv -w -fsanitize=undefined,float-cast-overflow -fno-sanitize-recover=all out/p$s.c -o out/p$s.ub -lm 2> /dev/null || ! timeout 20 out/p$s.ub > /dev/null 2>&1; then invalid=$((invalid+1)); rm -f out/p$s.*; continue; fi
  rm -f out/p$s.ub
  clang -E -P -w out/p$s.c -o out/p$s.i
  if ! timeout 20 $gen out/p$s.i -o out/p$s.o --quiet 2> out/p$s.err; then bail=$((bail+1)); echo "seed $s: $(head -1 out/p$s.err)"; continue; fi
  if ! clang out/p$s.o -o out/p$s.exe -lm 2> out/p$s.lerr; then bad=$((bad+1)); echo "seed $s: link"; continue; fi
  timeout 10 out/p$s.exe > out/p$s.out 2>&1; s1=$?
  # A NaN's sign isn't C's to fix (clang's a * b - c negates c for a fused multiply-add, the generator subtracts).
  sed -i 's/-nan/nan/g' out/p$s.out out/p$s.refout
  if [ $s1 -eq 0 ] && cmp -s out/p$s.out out/p$s.refout; then same=$((same+1)); rm -f out/p$s.*; else bad=$((bad+1)); echo "seed $s: DIFFERENT (status $s1)"; fi
done
echo "seeds $first..$((first+count-1)): same $same bail $bail different $bad invalid $invalid"
