#!/bin/bash
# runa.sh FILE DRIVERDIR: like run.sh with libatomic
f=$1; d=$2; b=$(basename $f .c)
( clang -w -O1 $f -o $b.clang -latomic && ./$b.clang > $b.clang.txt; clang -w -O1 -c $f -o $b.clang.o ) &
( gcc -w -O1 $f -o $b.gcc -latomic && ./$b.gcc > $b.gcc.txt ) &
( $d/buster-cc -c $f -o $b.cc.o && clang -no-pie $b.cc.o -o $b.cc -latomic && ./$b.cc > $b.cc.txt ) &
for l in 1 2; do ( $d/buster-opt --wf-opt -O$l -c $f -o $b.o$l.o && clang -no-pie $b.o$l.o -o $b.o$l -latomic && ./$b.o$l > $b.o$l.txt ) & done
wait
