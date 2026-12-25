#!/bin/bash
# link-pads.sh DIR ARM PAD...: DIR's objects linked with PAD bytes in front of the code, into prog/ARM.PROGRAM.PAD
set -eu; d=$1; a=$2; shift 2; mkdir -p prog; t=$(mktemp -d)
for p in "$@"; do
    printf '.section .text\n.p2align 4\n.skip %d, 0xcc\n.section .note.GNU-stack,"",@progbits\n' $p > $t/pad.s; clang -c $t/pad.s -o $t/pad.o
    clang -no-pie $t/pad.o $d/link.o ../blake/blake3*unix.o -o prog/$a.link.$p -lpthread -lm -lrt -ldl; clang -no-pie $t/pad.o $d/rad.o -o prog/$a.rad.$p -lpthread -lm -lrt -ldl
    clang -no-pie $t/pad.o $d/sqlite3.o $d/speedtest1.o -o prog/$a.st.$p -lm; clang -no-pie $t/pad.o $d/lua_*.o -o prog/$a.lua.$p -lm -ldl
done; rm -rf $t
