#!/bin/bash
# csm.sh FIRST LAST [csmith options...] : random programs, tape vs clang -O0
B=${B:-/home/user/buster/build/tapehunt/compiler-release}
first=$1; last=$2; shift 2
out=${OUT:-/home/user/buster/build/tapehunt/csm}; mkdir -p $out
d=$(mktemp -d ${TMPDIR:-/tmp}/csm.XXXXXX)
kept=0; left=0; diff=0; skip=0
for s in $(seq $first $last); do
  csmith --seed $s "$@" > $d/p0.c 2>/dev/null || continue
  if [ -n "$FIX" ]; then /home/user/buster/build/tapehunt/fixcc.py $d/p0.c $d/p.c; else cp $d/p0.c $d/p.c; fi
  clang -O0 -w -I/usr/include/csmith $d/p.c -o $d/c.exe 2>/dev/null || { skip=$((skip+1)); continue; }
  timeout 5 $d/c.exe > $d/c.out 2>&1; crc=$?
  [ $crc = 124 ] && { skip=$((skip+1)); continue; }
  rm -f $d/bails $d/t.o
  BUSTER_TEST_TAPE_BAILS=$d/bails timeout 30 $B -c -w -I/usr/include/csmith $d/p.c -o $d/t.o 2>$d/t.err; trc=$?
  if [ $trc != 0 ]; then echo "seed $s: tape rc=$trc $(head -c 200 $d/t.err)"; cp $d/p.c $out/rc-$s.c; continue; fi
  if [ -s $d/bails ]; then left=$((left+1)); echo "$s $(cut -c1-80 $d/bails | head -1)" >> $out/bails.log; else kept=$((kept+1)); fi
  clang $d/t.o -o $d/t.exe -lm 2>$d/link.err || { echo "seed $s: link fail $(head -c 200 $d/link.err)"; cp $d/p.c $out/link-$s.c; continue; }
  timeout 20 $d/t.exe > $d/t.out 2>&1; rc=$?
  if [ $rc != $crc ] || ! cmp -s $d/c.out $d/t.out; then diff=$((diff+1)); echo "seed $s: RUNDIFF clang=[$(cat $d/c.out) rc=$crc] buster=[$(head -c 80 $d/t.out) rc=$rc] kept=$([ -s $d/bails ] && echo no || echo yes) opts=$*"; cp $d/p.c $out/diff-$s.c; fi
done
echo "seeds $first..$last: kept=$kept left=$left diff=$diff skipped=$skip"
rm -rf $d
