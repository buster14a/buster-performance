#!/bin/bash
# interop.sh FILE.c [flags]: FILE.c holds a caller (-DCALLER) and a callee (-DCALLEE). Builds each half with the tape
# path (t), the full pipeline (n) and clang -O0 (c), links every pair and prints each program's output.
f=$1; shift
B=/home/user/buster/build/tapehunt/compiler-release
d=$(mktemp -d ${TMPDIR:-/tmp}/io.XXXXXX)
for h in CALLER CALLEE; do
  BUSTER_TEST_TAPE_BAILS=$d/$h.bails $B -c -w -D$h "$@" $f -o $d/$h.t.o || echo "tape rc=$?"
  [ -s $d/$h.bails ] && echo "tape LEFT $h: $(cat $d/$h.bails)"
  $B --no-tape -c -w -D$h "$@" $f -o $d/$h.n.o || echo "no-tape rc=$?"
  clang -c -w -D$h "$@" $f -o $d/$h.c.o
done
for a in t n c; do for b in t n c; do
  clang $d/CALLER.$a.o $d/CALLEE.$b.o -o $d/x -lm -lpthread 2>/dev/null || { echo "caller=$a callee=$b: LINKFAIL"; continue; }
  out=$(timeout 10 $d/x 2>&1); rc=$?
  echo "caller=$a callee=$b: $(echo "$out" | tr '\n' ' ')[rc=$rc]"
done; done
rm -rf $d
