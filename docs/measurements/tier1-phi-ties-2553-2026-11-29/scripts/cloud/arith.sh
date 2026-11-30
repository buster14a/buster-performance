#!/usr/bin/env bash
# arith.sh COMPILER OUT [SCRIPT]: Lua 5.4.8 by COMPILER --tier1 (33 units, the record's flags), then callgrind of one
# script (arithmetic by default); prints the total and luaV_execute's instructions.
set -u
S=/tmp/claude-0/-home-user/df9fcf9e-b1ce-56aa-9817-5ce73d395774/scratchpad
I=$S/inputs
compiler=$(readlink -f "$1"); mkdir -p "$2"; out=$(readlink -f "$2"); script=${3:-arithmetic}
cd "$out"
units="lapi lcode lctype ldebug ldo ldump lfunc lgc llex lmem lobject lopcodes lparser lstate lstring ltable ltm lundump lvm lzio lauxlib lbaselib lcorolib ldblib liolib lmathlib loadlib loslib lstrlib ltablib lutf8lib linit lua"
if [ ! -e lua ]; then
    for n in $units; do echo $n; done | xargs -P 4 -I{} "$compiler" --tier1 --lanes 1 -fno-asynchronous-unwind-tables -march=x86-64 -c -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX '-Dluai_makeseed(L)=0x2768u' "$I/lua-5.4.8/src/{}.c" -o {}.o
    clang -no-pie $(for n in $units; do printf '%s.o ' $n; done) -lm -ldl -o lua
fi
(cd $I/scripts && valgrind --tool=callgrind --callgrind-out-file=$out/$script.cg "$out/lua" $script.lua > $out/$script.out 2>/dev/null)
callgrind_annotate --threshold=100 $out/$script.cg 2>/dev/null | grep -E "PROGRAM TOTALS|luaV_execute" | head -3
