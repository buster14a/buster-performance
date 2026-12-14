#!/bin/bash
# buster#4991: private copies of the corpora in /dev/shm/graft-4991 (the gates and the bench edit sources in place).
set -e
B=~/buster-fast-bench
W=/dev/shm/graft-4991
rm -rf $W && mkdir -p $W/sq $W/lua $W/musl $W/rad $W/logs
cp $B/wf-corpus/sqlite/sqlite3.c $B/wf-corpus/sqlite/sqlite3.h $B/wf-corpus/sqlite/sqlite3ext.h $W/sq/
cp -r $B/wf-m1/corpora/lua-5.4.8/src $W/lua/src
cp -r $B/wf-corpus/libc $W/musl/libc
cp -r $B/wf-corpus/musl-generated $W/musl/musl-generated
cp -r $B/wf-vs-tape-agy/rad/raddebugger-tape-5b0d5f6 $W/rad/
ls $W/lua/src/*.c | grep -v "/luac.c" > $W/lua/inputs.txt
ls $W/lua/src/*.h > $W/lua/headers.txt
M=$W/musl
echo "-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$M/libc/musl/arch/x86_64 -I$M/libc/musl/arch/generic -I$M/musl-generated/obj/src/internal -I$M/libc/musl/src/include -I$M/libc/musl/src/internal -I$M/musl-generated/obj/include -I$M/libc/musl/include" > $M/flags.txt
wc -l $W/lua/inputs.txt $W/lua/headers.txt
du -sh $W
