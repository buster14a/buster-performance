# Hermetic units: every input comes from the pinned corpus, at the same absolute path on the 9700X and in the container.
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
MH="-nostdinc -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/include -I$C/libc/musl/include"
MUSL="-w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I$C/libc/musl/arch/x86_64 -I$C/libc/musl/arch/generic -I$C/musl-generated/obj/src/internal -I$C/libc/musl/src/include -I$C/libc/musl/src/internal -I$C/musl-generated/obj/include -I$C/libc/musl/include -c"
UNITS="sqlite3 shell vfprintf"
args_sqlite3="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/sqlite3.c -o /dev/shm/dm/sqlite3.o"
args_shell="-c -w $MH -I$C/sqlite -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION $C/sqlite/shell.c -o /dev/shm/dm/shell.o"
args_vfprintf="$MUSL $C/libc/musl/src/stdio/vfprintf.c -o /dev/shm/dm/vfprintf.o"
