#!/bin/bash
# freeze.sh CASE.c ARG: clang -O0, clang -O2 -fwrapv with UBSan, and the tape path (BUSTER_COMPILER, buster's
# build/compiler); the three results. Run in this directory.
f=$1; a=$2; b=${f%.c}
B=${BUSTER_COMPILER:-build/compiler}
clang -O0 -w -mavx2 -mavx512bw -mavx512vbmi -mcx16 -mssse3 $f main.c -o $b-o0 && r0=$(./$b-o0 $a)
clang -O2 -fwrapv -w -fsanitize=undefined -fno-sanitize-recover=all -mavx2 -mavx512bw -mavx512vbmi -mcx16 -mssse3 $f main.c -o $b-o2 && r2=$(./$b-o2 $a)
rm -f $b.o; $B -c --tape -w $f -o $b.o 2>/dev/null; kind=$(readelf -p .comment $b.o 2>/dev/null | grep -o 'buster[a-z -]*')
clang $b.o main.c -o $b-tape && rt=$(./$b-tape $a)
echo "$f arg=$a  O0=$r0  O2=$r2  tape=$rt ($kind) $([ "$r0" = "$r2" ] && [ "$r0" = "$rt" ] && echo OK || echo MISMATCH)"
