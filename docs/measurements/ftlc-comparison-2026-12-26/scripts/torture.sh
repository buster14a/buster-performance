#!/bin/bash
# GCC c-torture/execute. A test counts when gcc-14 -O0 and clang -O0 and -O2 all compile it and exit 0.
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; T=$1; O=$2; mkdir -p $O
one() {
  t=$1 n=$(basename $t .c); d=$O/$n; mkdir -p $d; cd $d
  opt=$(grep -oE 'dg-(additional-)?options "[^"]*"' $t | sed 's/.*"\(.*\)"/\1/' | tr '\n' ' ')
  std=-std=gnu17; case "$opt" in *-std=*) std="";; esac
  F="$std -w $opt -I$T"
  ok=1
  gcc-14 -O0 $F -fpermissive $t -o g0 -lm > g0.log 2>&1 && timeout 10 ./g0 > /dev/null 2>&1 || ok=0
  clang -O0 $F $t -o c0 -lm > c0.log 2>&1 && timeout 10 ./c0 > /dev/null 2>&1 || ok=0
  clang -O2 $F $t -o c2 -lm > c2.log 2>&1 && timeout 10 ./c2 > /dev/null 2>&1 || ok=0
  if [ $ok = 0 ]; then echo "$n SKIP"; rm -f g0 c0 c2; return; fi
  r="$n REF"
  st() { timeout 20 ./$2 > $2.out 2>&1; e=$?; if [ $e -eq 0 ]; then r="$r $1=ok"; else r="$r $1=run$e"; fi; }
  for l in O0 O3; do timeout 60 $S/bin/ftlc -$l $F $t -o f$l > f$l.log 2>&1; e=$?; if [ $e -eq 0 ]; then st ftlc-$l f$l; else r="$r ftlc-$l=refused$e"; fi; done
  if timeout 60 $B/buster-wf-cc $F -c $t -o b0.o > b0.log 2>&1 && clang -no-pie b0.o -o b0 -lm >> b0.log 2>&1; then st buster-O0 b0; else r="$r buster-O0=refused"; fi
  if timeout 60 $B/buster-wf-opt --wf-opt -O2 $F -c $t -o b2.o > b2.log 2>&1 && clang -no-pie b2.o -o b2 -lm >> b2.log 2>&1; then st buster-O2 b2; else r="$r buster-O2=refused"; fi
  echo "$r"; rm -f g0 c0 c2 b0.o b2.o
}
export -f one; export S B T O
ls $T/*.c $T/ieee/*.c 2>/dev/null | xargs -P 4 -I{} bash -c 'one {}' > $O/results.txt 2>/dev/null
echo "tests $(wc -l < $O/results.txt)  counted $(grep -c ' REF' $O/results.txt)"
for c in ftlc-O0 ftlc-O3 buster-O0 buster-O2; do echo "$c $(grep -oE "$c=[a-z]*" $O/results.txt | sort | uniq -c | tr '\n' ' ')"; done
