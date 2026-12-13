#!/bin/bash
# lua-link.sh COMPILER OUT [ARGS...]: gcc's -g -static Lua 5.4.8 link (benchpress's gcc 16.2.1, its collect2 line) by
# link-foreign.
cd ~/buster-fast-bench/4356-claude/lua/obj || exit 1
C=$1; O=$2; shift 2
G=/usr/lib/gcc/x86_64-pc-linux-gnu/16; L=/usr/lib
exec "$C" link-foreign "$@" --build-id --hash-style=gnu -m elf_x86_64 -static -o "$O" $L/crt1.o $L/crti.o $G/crtbeginT.o -L$G -L$L -L/lib \
    lapi.o lauxlib.o lbaselib.o lcode.o lcorolib.o lctype.o ldblib.o ldebug.o ldo.o ldump.o lfunc.o lgc.o linit.o liolib.o llex.o lmathlib.o lmem.o \
    loadlib.o lobject.o lopcodes.o loslib.o lparser.o lstate.o lstring.o lstrlib.o ltable.o ltablib.o ltm.o lua.o lundump.o lutf8lib.o lvm.o lzio.o \
    -lm --start-group -lgcc -lgcc_eh -latomic_asneeded -lc --end-group $G/crtend.o $L/crtn.o
