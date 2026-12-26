#!/bin/bash
# The torture tests both references pass, through buster with library builtins mapped to libc (compat.h) and dropped tuning options.
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; T=$1; O=$2; R=$3; mkdir -p $O
one() {
  n=$1; t=$T/$n.c; [ -f $t ] || t=$T/ieee/$n.c; d=$O/$n; mkdir -p $d; cd $d
  opt=$(grep -oE 'dg-(additional-)?options "[^"]*"' $t | sed 's/.*"\(.*\)"/\1/' | tr '\n' ' ')
  case "$opt" in *gnu89*|*c89*) echo "$n C89"; return;; esac
  keep=""; for x in $opt; do case $x in -fno-ivopts|-fmodulo-sched|-fno-vect-cost-model|-mno-mmx|-ftrapping-math|-fno-trapping-math|-fsignaling-nans|-finput-charset=utf-8) ;; *) keep="$keep $x";; esac; done
  case "$keep" in *-std=*) ;; *) keep="-std=gnu17 $keep";; esac
  F="-w $keep -I$T -include $S/scripts/compat.h"; r="$n REF"
  st() { timeout 20 ./$2 > $2.out 2>&1; e=$?; if [ $e -eq 0 ]; then r="$r $1=ok"; else r="$r $1=run$e"; fi; }
  if timeout 60 $B/buster-wf-cc $F -c $t -o b0.o > b0.log 2>&1 && clang -no-pie b0.o -o b0 -lm >> b0.log 2>&1; then st buster-O0 b0; else r="$r buster-O0=refused"; fi
  if timeout 60 $B/buster-wf-opt --wf-opt -O2 $F -c $t -o b2.o > b2.log 2>&1 && clang -no-pie b2.o -o b2 -lm >> b2.log 2>&1; then st buster-O2 b2; else r="$r buster-O2=refused"; fi
  echo "$r"
}
export -f one; export S B T O
grep ' REF' $R | cut -d' ' -f1 | xargs -P 4 -I{} bash -c 'one {}' > $O/results.txt 2>/dev/null
echo "counted $(grep -c ' REF' $O/results.txt)  C89 $(grep -c ' C89' $O/results.txt)"
for c in buster-O0 buster-O2; do echo "$c $(grep -oE "$c=[a-z]*" $O/results.txt | sort | uniq -c | tr '\n' ' ')"; done
