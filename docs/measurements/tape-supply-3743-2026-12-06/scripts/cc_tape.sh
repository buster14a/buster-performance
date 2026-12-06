#!/bin/bash
# cc_tape.sh OUT.o [EXTRA-FLAGS...]: the tape unit's object as the znver5 Release build compiles it (the command is
# ninja's own for c_tape.c.o), with extra flags, written to OUT.o. The study header is left as it is.
set -euo pipefail
out=$1; shift
TC=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin
cd /home/user/buster/build/cmake/znver5-g0
$TC/clang -DCMAKE_INTDIR=\"Release\" -march=znver5 -I/home/user/buster/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF -DBUSTER_CLANG_DEFAULT_TARGET=\"x86_64-unknown-linux-gnu\" -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -fmacro-prefix-map=/home/user/buster/= "$@" -o "$out" -c /home/user/buster/src/buster/compiler/c_tape.c
