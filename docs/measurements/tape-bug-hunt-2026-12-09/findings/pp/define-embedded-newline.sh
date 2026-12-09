#!/bin/sh
# usage: sh define-embedded-newline.sh [compiler]   (run in this directory)
B=${1:-../../compiler-release}
T=$(mktemp -d)
D='-DY=1
#define Z 2'
BUSTER_TEST_TAPE_BAILS=$T/bails $B -c "$D" define-embedded-newline.c -o $T/t.o; echo "tape rc=$? bails=[$(cat $T/bails 2>/dev/null)]"
$B -c --no-tape "$D" define-embedded-newline.c -o $T/n.o; echo "no-tape rc=$?"
clang -c "$D" define-embedded-newline.c -o $T/c.o; echo "clang rc=$?"
for o in t n c; do clang $T/$o.o -o $T/$o.exe && echo "$o: $($T/$o.exe)"; done
# the plain redefinition, kept silently:
printf 'int x = X;\n' > $T/r.c
BUSTER_TEST_TAPE_BAILS=$T/bails2 $B -c -DX=1 -DX=2 $T/r.c -o $T/r.o; echo "tape -DX=1 -DX=2 rc=$? bails=[$(cat $T/bails2 2>/dev/null)]"
$B -c --no-tape -DX=1 -DX=2 $T/r.c -o $T/rn.o 2>&1 | grep warning
rm -rf $T
