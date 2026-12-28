#!/bin/bash
# cmpf.sh FILE DRIVERS : how each compiler differs from clang
b=$(basename $1 .c); rm -f $b.*.txt; ./run.sh $1 $2 2>&1 | grep -i error | head
for x in gcc cc o1 o2; do echo "== $x: $(wc -l < $b.$x.txt) lines, $(diff $b.clang.txt $b.$x.txt | grep -c '^>') differ"; diff $b.clang.txt $b.$x.txt | grep '^>' | head -${3:-30}; done
