#!/bin/bash
# one.sh SEED FNS BIN... : one file of generated functions, clang's output against each compiler's
S=${WORK:?a directory with the inputs, the builds and zen5.flags}; G=$S/gen; P=$S/prog; seed=$1; fns=$2; shift 2
w=$G/w${GEN}/$seed; mkdir -p $w; python3 $G/${GEN:-genloop}.py $seed $fns $w/t
clang -O1 -w -c $w/t_main.c -o $w/m.o && clang -O1 -w -c $w/t.c -o $w/c.o 2> $w/ref.txt && clang $w/m.o $w/c.o -o $w/c.exe && timeout 20 $w/c.exe > $w/c.txt; [ $? = 0 ] || { echo "$seed REF"; exit; }
bad=0
for b in "$@"; do bin=${b%:*}; lvl=${b#*:}
  $P/bin/$bin -w -$lvl --opt-strict -c $w/t.c -o $w/o.o 2> $w/err.txt; r=$?
  if [ $r != 0 ]; then echo "$seed $bin $lvl COMPILE $(head -c 200 $w/err.txt | tr '\n' ' ')"; bad=1; continue; fi
  $P/bin/$bin -w -$lvl --opt-strict --opt-verify -c $w/t.c -o $w/o2.o 2> $w/err.txt || { echo "$seed $bin $lvl VERIFY $(grep -o 'opt-verify:.*' $w/err.txt | head -c 160)"; bad=1; }
  clang $w/m.o $w/o.o -o $w/o.exe && timeout 20 $w/o.exe > $w/o.txt; r=$?
  if ! cmp -s $w/o.txt $w/c.txt || [ $r != 0 ]; then echo "$seed $bin $lvl WRONG exit $r $(diff $w/c.txt $w/o.txt | grep '^>' | awk '{print $2}' | sort | uniq -c | sort -rn | head -4 | awk '{printf "%s(%s) ",$2,$1}')"; bad=1; fi
done
[ $bad = 0 ] && rm -r $w; true
