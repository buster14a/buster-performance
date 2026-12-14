#!/bin/bash
# run.sh NAME: compile NAME.c by the tape path, link with clang, compare with clang's own build's output.
cd /tmp/claude-0/f80
B=/home/user/buster/build/compiler
n=$1
rm -f bails.txt $n.o
BUSTER_TEST_TAPE_BAILS=bails.txt $B --tape -w $FLAGS -c -o $n.o $n.c 2>&1 | head
[ -s bails.txt ] && { echo "BAIL: $(cat bails.txt)"; }
readelf -p .comment $n.o | grep -o "buster[a-z ]*" | tr '\n' ' '
[ -f $n.ref.out ] || { clang -w -O1 -o $n.ref $n.c -lm 2>&1 | head -5; timeout 10 ./$n.ref > $n.ref.out; }
clang -o $n.tape $n.o -lm && timeout 10 ./$n.tape > $n.tape.out; echo "exit $?"
cmp $n.ref.out $n.tape.out && echo SAME || diff $n.ref.out $n.tape.out | head -${2:-40}
