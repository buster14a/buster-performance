#!/bin/bash
set -euo pipefail
bin="$1"; out="$2"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p "$out"
"$bin" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/sqlite3.c" -o "$out/sqlite3.o"
"$bin" -w -c -DSQLITE_THREADSAFE=0 -DSQLITE_OMIT_LOAD_EXTENSION "-I$C/sqlite" "$C/sqlite/shell.c" -o "$out/shell.o"
"$bin" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "$C/libc/musl/src/stdio/vfprintf.c" -o "$out/vfprintf.o"
sha256sum "$out/sqlite3.o" "$out/shell.o" "$out/vfprintf.o"
