#!/bin/bash
# zobj.sh TREE OUT: TREE's main_unit_dynamic.c compiled as Release compiles it (-O3, -march=znver5) to an object, and
# executable_resolve_symbols disassembled from it into OUT (addresses and registers as objdump prints them).
tree=$1; out=$2
CC=/root/.cache/buster/toolchain/4444af0bee44de2d/llvm-23.1.4/bin/clang
$CC -march=znver5 -I$tree/src -fwrapv -funsigned-char -fno-strict-aliasing -Wall -Werror -fno-stack-protector -DBUSTER_HOST_SSP_DEFAULT=BUSTER_PREDEFINES_SSP_OFF '-DBUSTER_CLANG_DEFAULT_TARGET="x86_64-unknown-linux-gnu"' -DBUSTER_EXECUTABLE_UNIT -DBUSTER_HOST_STATIC=1 -ffunction-sections -O3 -c -o $out.o $tree/src/buster/compiler/main_unit_dynamic.c || exit 1
objdump -d --no-show-raw-insn -r --section=.text.executable_resolve_symbols $out.o | sed -E 's/^ *[0-9a-f]+:\s*//' | grep -E "^[a-z]" > $out
wc -l < $out
