#!/bin/sh
# Builds the ceilings benchmark, the guard-page test and the extra prefix-sum forms with the pinned clang (LLVM 23.1.4)
# at the flags buster#4964 compares against (-O3 -march=znver5), and summarizes what clang emits for ../premises.
# On benchpress the sources sat in one directory; this is the same recipe for the record's layout.
set -eu
cd "$(dirname "$0")"
CLANG=${CLANG:-$HOME/.cache/buster/benchpress-clang/efdd1dbd089b99bfcfcde7b8eb1236163f2e88df5a981cca4f783ec9cb5e0378/bin/clang}
"$CLANG" --version | head -1
mkdir -p build
"$CLANG" -O3 -march=znver5 -Wall -Wextra -c naive.c -o build/naive.o
"$CLANG" -O3 -march=znver5 -Wall -Wextra -c best.c -o build/best.o
"$CLANG" -O2 -march=znver5 -Wall -Wextra main.c build/naive.o build/best.o -o build/ceilings
"$CLANG" -O2 -march=znver5 -Wall -Wextra guard.c build/naive.o build/best.o -o build/guard
"$CLANG" -O3 -march=znver5 -Wall -Wextra prefix2.c build/naive.o build/best.o -o build/prefix2
"$CLANG" -O3 -march=znver5 -fwrapv -funsigned-char -S -o build/premises.s ../premises/premises.c
"$CLANG" -O3 -march=znver5 -fwrapv -funsigned-char -S -o build/premises2.s ../premises/premises2.c
"$CLANG" -O3 -march=znver5 -S -o build/victim.s ../premises/victim.c
python3 ../premises/summarize.py build/premises.s > build/premises.summary.txt
python3 ../premises/summarize.py build/premises2.s q > build/premises2.summary.txt
