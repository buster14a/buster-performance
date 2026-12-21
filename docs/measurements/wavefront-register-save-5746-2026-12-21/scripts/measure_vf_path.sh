#!/bin/bash
set -euo pipefail
bin="$1"; out="$2"
C=/var/lib/buster-9700x/corpora/preprocessor-391e729af658
mkdir -p /dev/shm/5746-vf
cd /dev/shm/5746-vf
perf stat -j -r 11 -e instructions:u,cycles:u -- "$bin" -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 "-I$C/libc/musl/arch/x86_64" "-I$C/libc/musl/arch/generic" "-I$C/musl-generated/obj/src/internal" "-I$C/libc/musl/src/include" "-I$C/libc/musl/src/internal" "-I$C/musl-generated/obj/include" "-I$C/libc/musl/include" -c "$C/libc/musl/src/stdio/vfprintf.c" -o vf.o > "$out" 2>&1
