#!/bin/bash
# run from build/tapehunt: findings/abi/weak-after-tentative.sh
S=$(mktemp -d); C=./compiler-release; f=findings/abi/weak-after-tentative.c
BUSTER_TEST_TAPE_BAILS=$S/bails $C -w -c $f -o $S/t.o; echo "tape bails=[$(cat $S/bails 2>/dev/null)]"
$C --no-tape -w -c $f -o $S/n.o; clang -w -c $f -o $S/c.o; clang -w -c -DOTHER $f -o $S/other.o
for o in t n c; do echo "$o: $(readelf -sW $S/$o.o | awk '$8 == "a" {print $4, $5, $6, $8}')"; done
for o in t n c; do if clang $S/$o.o $S/other.o -o $S/$o 2> $S/$o.err; then echo "$o + other: links, prints $($S/$o)"; else echo "$o + other: $(grep -m1 -o 'duplicate symbol.*\|multiple definition.*' $S/$o.err)"; fi; done
rm -rf $S
