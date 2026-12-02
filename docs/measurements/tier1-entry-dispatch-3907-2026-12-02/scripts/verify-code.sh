#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname -- "$0")/compiler"
source ../../settings.sh
compiler=$PWD/../compilers/tuned
lua=$INPUTS/lua/lua-5.4.8/src
mkdir -p ../verify
flags=(--tier1 --verify -fno-asynchronous-unwind-tables -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u')
"$compiler" "${flags[@]}" -c -o ../verify/ldo.o "$lua/ldo.c" > ../verify/ldo.log 2>&1
"$compiler" "${flags[@]}" -S -o ../verify/ldo.s "$lua/ldo.c" >> ../verify/ldo.log 2>&1
objdump -d --disassemble=luaD_precall ../verify/ldo.o > ../verify/ldo-native.txt
for check in 'test-tier1-emit' 'test-tier1-pipeline' 'test-ir-optimize' 'test-check-debug --cross-check'; do
    read -r -a args <<< "$check"
    status=0
    "$compiler" "${args[@]}" > "../verify/${args[0]}.log" 2>&1 || status=$?
    printf '%s\t%s\n' "${args[0]}" "$status"
done
