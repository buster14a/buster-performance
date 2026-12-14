#!/bin/bash
# cc.sh TREE NAME: the import benchmark unit of TREE at Release flags for znver5, as a standalone executable sa/NAME.
S=/tmp/claude-0/s/088835983725/scratchpad
CL=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
cd "$1" && $CL -g -march=znver5 -Isrc -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF '-DBUSTER_CLANG_DEFAULT_TARGET="x86_64-unknown-linux-gnu"' -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -O3 -c src/buster/compiler/import_benchmark.c -o $S/sa/$2.o && $CL -static -o $S/sa/$2 $S/sa/$2.o $S/sa/main.c
