#!/bin/bash
# link-lua.sh DIR ARM PAD...: DIR's Lua objects with PAD bytes in front of the code, into mix/ARM.PAD
set -eu; d=$1; a=$2; shift 2; mkdir -p mix; t=$(mktemp -d)
for p in "$@"; do printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > $t/pad.s; clang -c $t/pad.s -o $t/pad.o; clang -no-pie $t/pad.o $d/lua_*.o -o mix/$a.$p -lm -ldl; done; rm -rf $t
