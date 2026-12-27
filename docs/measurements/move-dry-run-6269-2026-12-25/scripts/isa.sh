#!/bin/bash
# isa.sh TREE SOURCE OUT: builds the vector layer's test as CI does and runs it
cd "$1" || exit 1; export PATH=$(ls -d ~/.cache/buster/toolchain/*/llvm-23.1.4)/bin:$PATH; W="-Wall -Wextra -Werror"
mapfile -d '' -t z < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags); mapfile -d '' -t v < <(BUSTER_HOST_ARCH=v3 ./build.sh print-host-flags)
clang -std=c17 -O2 -Isrc "${z[@]}" -DBUSTER_ISA_TEST_REF $W -c $2 -o $3.r.o & clang -std=c17 -O2 -Isrc "${v[@]}" -DBUSTER_ISA_TEST_EMU $W -c $2 -o $3.e.o &
clang -std=c17 -O2 -march=x86-64 -DBUSTER_ISA_TEST_MAIN $W -c $2 -o $3.m.o & wait
clang $3.r.o $3.e.o $3.m.o -o $3 && $3 --repo . --require-avx512 > $3.log 2>&1; echo "$1 exit $?: $(tail -2 $3.log | cut -c1-260)"
