#!/bin/sh
# mc.sh COMPILER file.c out.o : musl compile line from wf_gates
cc=$1; shift
$cc -w -std=c99 -nostdinc -ffreestanding -D_XOPEN_SOURCE=700 -I/home/user/inputs/corpus/libc/musl/arch/x86_64 -I/home/user/inputs/corpus/libc/musl/arch/generic -I/home/user/inputs/corpus/musl-generated/obj/src/internal -I/home/user/inputs/corpus/libc/musl/src/include -I/home/user/inputs/corpus/libc/musl/src/internal -I/home/user/inputs/corpus/musl-generated/obj/include -I/home/user/inputs/corpus/libc/musl/include -c "$@"
