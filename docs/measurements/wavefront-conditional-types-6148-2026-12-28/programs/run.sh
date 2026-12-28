#!/bin/bash
# run.sh FILE DRIVERDIR : outputs of all compilers
f=$1; d=$2; b=$(basename $f .c)
( clang -w -O1 $f -o $b.clang && ./$b.clang > $b.clang.txt ) &
( gcc -w -O1 $f -o $b.gcc && ./$b.gcc > $b.gcc.txt ) &
( $d/buster-cc -c $f -o $b.cc.o && clang -no-pie $b.cc.o -o $b.cc && ./$b.cc > $b.cc.txt ) &
for l in 1 2; do ( $d/buster-opt --wf-opt -O$l -c $f -o $b.o$l.o && clang -no-pie $b.o$l.o -o $b.o$l && ./$b.o$l > $b.o$l.txt ) & done
wait
wc -l $b.*.txt | head -6
