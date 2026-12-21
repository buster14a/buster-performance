#!/usr/bin/env bash
# run_units.sh UNIT CPU: one stepped compile, with the object compared against an unstepped one.
set -euo pipefail
W=${W:-$PWD}
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
MH="-nostdinc -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/include -I$C/libc/musl/include"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
args_sqlite3="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/sqlite3.c"
args_shell="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/shell.c"
args_vfprintf="$MUSL $C/libc/musl/src/stdio/vfprintf.c"
u=$1
cpu=$2
v=args_$u
cd "$W"
./wf-cc ${!v} -o /dev/shm/dm/$u.xref.o
date -u +%FT%TZ
taskset -c "$cpu" ./step3 wf-cc2.tab out3_$u.bin 5dfe00 67500 57e000 5b4d2c 5d7220 69df08 -- ./wf-cc ${!v} -o /dev/shm/dm/$u.x.o
cmp /dev/shm/dm/$u.x.o /dev/shm/dm/$u.xref.o && echo "$u same-object $(sha256sum < /dev/shm/dm/$u.x.o)"
date -u +%FT%TZ
echo "run exit 0"
