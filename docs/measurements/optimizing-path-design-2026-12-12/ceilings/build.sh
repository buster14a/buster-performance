#!/bin/sh
# Builds the second ceilings benchmark with the pinned clang (LLVM 23.1.4) at -O3 -march=znver5. The floating loops
# are built twice: with clang's default contraction and with -ffp-contract=off.
set -eu
cd "$(dirname "$0")"
CLANG=${CLANG:-$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang}
"$CLANG" --version | head -1
mkdir -p build
flags="-O3 -march=znver5 -Wall -Wextra"
"$CLANG" $flags -c plain.c -o build/plain.o
"$CLANG" $flags -c hand.c -o build/hand.o
"$CLANG" $flags -ffp-contract=off -DSUFFIX=_nofma -DPLAIN_FLOAT_ONLY -c plain.c -o build/plain_nofma.o
"$CLANG" $flags -ffp-contract=off -DSUFFIX=_nofma -DFUSED=0 -c hand.c -o build/hand_nofma.o
"$CLANG" -O2 -march=znver5 -Wall -Wextra main.c build/plain.o build/hand.o build/plain_nofma.o build/hand_nofma.o -o build/ceilings2
