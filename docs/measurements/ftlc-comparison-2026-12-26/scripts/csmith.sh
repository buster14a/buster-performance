#!/bin/bash
# Csmith seeds A..B, option set by seed % 8. Reference: clang -O0 and -O2 both build, finish (6 s, 1 s) and print the same.
# Every link has -lm. A line "SEED CMP ..." is a compared program; the others say why a seed was left out.
S=/tmp/claude-0/s/848372609276/scratchpad; B=$S/buster-build; O=$1; mkdir -p $O
SETS=("" "--float" "--max-expr-complexity 15 --max-block-depth 5" "--inline-function --inline-function-prob 60" "--builtins --disable-builtin-kinds x86" "--no-volatiles --no-volatile-pointers" "--packed-struct --bitfields" "--no-packed-struct --max-funcs 15")
one() {
  s=$1; d=$O/$s; rm -rf $d; mkdir -p $d; cd $d
  csmith --seed $s $OPTS --output case.c > gen.log 2>&1 || { echo "$s GENFAIL"; return; }
  F="-I/usr/include/csmith -w"
  clang -O0 $F case.c -o c0 -lm > ref.log 2>&1 && clang -O2 $F case.c -o c2 -lm >> ref.log 2>&1 || { echo "$s NOREF-COMPILE"; return; }
  timeout 6 ./c0 > c0.out 2>&1; r0=$?; timeout 1 ./c2 > c2.out 2>&1; r2=$?
  if [ $r0 -ne 0 ] || [ $r2 -ne 0 ] || ! cmp -s c0.out c2.out; then echo "$s NOREF-RUN"; rm -f c0 c2; return; fi
  r="$s CMP"
  st() { timeout 20 ./$2 > $2.out 2>&1; e=$?; if [ $e -ne 0 ]; then r="$r $1=run$e"; elif cmp -s c0.out $2.out; then r="$r $1=ok"; else r="$r $1=wrong"; fi; rm -f $2; }
  for l in O0 O3; do timeout 60 $S/bin/ftlc -std=gnu17 -$l $F case.c -o f$l > f$l.log 2>&1; e=$?; if [ $e -eq 0 ]; then st ftlc-$l f$l; else r="$r ftlc-$l=refused$e"; fi; done
  if timeout 60 $B/buster-wf-cc $F -c case.c -o b0.o > b0.log 2>&1 && clang -no-pie b0.o -o b0 -lm >> b0.log 2>&1; then st buster-O0 b0; else r="$r buster-O0=refused"; fi
  if timeout 60 $B/buster-wf-opt --wf-opt -O2 $F -c case.c -o b2.o > b2.log 2>&1 && clang -no-pie b2.o -o b2 -lm >> b2.log 2>&1; then st buster-O2 b2; else r="$r buster-O2=refused"; fi
  echo "$r"; rm -f c0 c2 b0.o b2.o
}
export -f one; export S B O
for k in 0 1 2 3 4 5 6 7; do OPTS="${SETS[$k]}"; export OPTS; seq $2 $3 | awk -v k=$k '$1 % 8 == k' | xargs -P 4 -I{} bash -c 'one {}'; done > $O/results.txt 2>/dev/null
echo "seeds $(wc -l < $O/results.txt) compared $(grep -c ' CMP ' $O/results.txt) no reference: compile $(grep -c NOREF-COMPILE $O/results.txt) run $(grep -c NOREF-RUN $O/results.txt) generator $(grep -c GENFAIL $O/results.txt)"
for c in ftlc-O0 ftlc-O3 buster-O0 buster-O2; do echo "$c $(grep ' CMP ' $O/results.txt | grep -oE "$c=[a-z]*" | sort | uniq -c | tr '\n' ' ')"; done
echo "== wrong or crashed (first 15)"; grep ' CMP ' $O/results.txt | grep -E "=(run[0-9]+|wrong)" | head -15
echo "== refusals"; for s in $(grep ' CMP ' $O/results.txt | grep "refused" | cut -d' ' -f1); do for f in fO0 fO3 b0 b2; do grep -hm1 -E "error|undefined" $O/$s/$f.log 2>/dev/null | sed -E "s/^[^ ]*: //; s/.*\.c\): //; s/'[^']*'/'X'/g; s/[0-9]+/N/g; s/^/$f: /" | cut -c1-130; done; done | sort | uniq -c | sort -rn | head -12
