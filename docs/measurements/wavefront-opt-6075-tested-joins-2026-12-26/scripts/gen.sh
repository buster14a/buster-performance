#!/bin/bash
# conds.sh DRIVER FIRST LAST FUNCTIONS [LEVEL]: random conditions of these seeds from DRIVER against clang -O1; prints what differs
D=$1; T=/tmp/claude-0/s/038137940478/scratchpad/c75; O=${5:--O2}; W=$(mktemp -d /dev/shm/cn.XXXX)
one() { local s=$1; python3 $T/${GEN:-conds.py} $s $4 > $W/$s.c; clang -w -O1 -fwrapv -fno-strict-aliasing $W/$s.c -o $W/$s.r 2> $W/$s.ce || { echo "seed $s: clang refuses: $(grep -m1 error $W/$s.ce)"; return; }
  $3 $O --opt-verify -w -c $W/$s.c -o $W/$s.o 2> $W/$s.e || { echo "seed $s: $(tail -1 $W/$s.e)"; return; }
  clang -no-pie $W/$s.o -o $W/$s.x; timeout 20 $W/$s.r > $W/$s.1; timeout 20 $W/$s.x > $W/$s.2; cmp -s $W/$s.1 $W/$s.2 || echo "seed $s: $(diff $W/$s.1 $W/$s.2 | grep -c '^<') of $4 functions differ, first f$(diff $W/$s.1 $W/$s.2 | grep -m1 '^[<>]' | awk '{print $2}')"; rm -f $W/$s.*; }
export -f one; export T W O GEN; seq $2 $3 | xargs -P 4 -I{} bash -c "one {} x $D $4"; echo "done: seeds $2..$3 of $4 functions"; rm -rf $W
