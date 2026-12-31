#!/bin/bash
# mk.sh TREE DRIVER(cc|opt) OUT [extra compile flags...]
set -e
T=$1; D=$2; O=$3; shift 3
LL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin; export PATH=$LL:$PATH
cd $T
HF="-march=x86-64-v4 -maes -mgfni -mvaes -mavx512vbmi -mavx512vbmi2 -mavx512vpopcntdq -mavx512bitalg -mavx512vnni -mtune=znver5"
CF=$(sed -n "s/^buster-$D compile //p" src/buster/app/drivers.flags)
LF=$(sed -n "s/^buster-$D link //p" src/buster/app/drivers.flags)
clang $HF $CF -Isrc "$@" -c src/buster/app/$D.c -o $O.o
clang $LF $O.o -o $O
