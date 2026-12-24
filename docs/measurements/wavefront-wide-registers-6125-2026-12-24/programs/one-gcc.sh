#!/bin/bash
# one-gcc.sh SEED: gcc against ours for both levels, in all four pairings
D=${1:?}; O=${DRIVER:?the driver to test}; H=$(cd "$(dirname "$0")" && pwd); W=${WORK:-/tmp/wide-programs}
for l in 3 4; do w=$W/$D-$l; mkdir -p $w; python3 $H/gen.py $D $l $w/t || { echo "$D $l GEN"; continue; }
a="-march=x86-64-v$l"; ok=1
gcc $a -O1 -w -Wno-psabi -ffp-contract=off -c $w/t_main.c -o $w/m.o && for s in 0 1; do gcc $a -O1 -w -Wno-psabi -ffp-contract=off -c $w/t_$s.c -o $w/c$s.o || ok=0; done
for s in 0 1; do $O $a -O2 -w --opt-strict --opt-verify -c $w/t_$s.c -o $w/o$s.o > $w/err$s.txt 2>&1 || { ok=0; echo "$D $l COMPILE $(head -c 200 $w/err$s.txt | tr '\n' ' ')"; }; done
[ $ok = 1 ] || continue
clang $w/m.o $w/c0.o $w/c1.o -o $w/cc && $w/cc > $w/cc.txt || { echo "$D $l REF"; continue; }
bad=0; for p in "o0 c1" "c0 o1" "o0 o1"; do set -- $p; clang $w/m.o $w/$1.o $w/$2.o -o $w/x && timeout 20 $w/x > $w/x.txt; r=$?; cmp -s $w/x.txt $w/cc.txt && [ $r = 0 ] || { echo "$D $l WRONG $p exit $r"; bad=1; }; done
[ $bad = 0 ] && { echo "$D $l ok $(objdump -d $w/o0.o $w/o1.o | grep -c vzeroupper)"; rm -r $w; }; done
