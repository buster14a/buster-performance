#!/usr/bin/env bash
N=/home/david/dev/buster/build/compiler; B=/tmp/claude-1000/s/912583427239/scratchpad/radb/bin-base
bail() { rm -f b.txt; BUSTER_TEST_TAPE_BAILS=b.txt "$1" -c --tape "$2" -o o.o >/dev/null 2>&1; if grep -q 'Wconstant-conversion' b.txt 2>/dev/null; then echo 1; else echo 0; fi; }
agree=0; total=0
for f in *.c; do
  cw=$(clang -fsyntax-only -Wconstant-conversion $f 2>&1 | grep -c 'Wconstant-conversion'); [ "$cw" -gt 0 ] && cw=1
  n=$(bail $N $f); b=$(bail $B $f); total=$((total+1))
  if [ "$cw" = "$n" ]; then agree=$((agree+1)); else echo "differs from clang: $f clang=$cw new=$n base=$b"; fi
done
echo "$agree/$total match clang"
