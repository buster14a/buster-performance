#!/bin/bash
# reach.sh LINKER WORK [ROUNDS]: a link whose .eh_frame's bytes decide whether an address may be past the 32-bit references'
# reach (#6628), on 1, 2, 3, 4 and 8 lanes, each ROUNDS times: how often each output came, with its .got's size.
set -eu
ld=$(realpath "$1"); mkdir -p "$2"; cd "$2"; rounds=${3:-20}
cat > frames.s <<'A'
.section .note.GNU-stack,"",@progbits
.altmacro
.macro load n
.globl far_\n
.type far_\n,@function
far_\n: mov far_\n@GOTPCREL(%rip),%rax
ret
.size far_\n,.-far_\n
.endm
.macro cies n
.section .eh_frame,"a",@unwind,unique,\n
.p2align 3
.rept 8
.long 20,0
.byte 1
.asciz "zR"
.byte 1,0x78,16,1,0x1b,12,7,0x80|(cie&127),0x80|((cie>>7)&127),(cie>>14)&127,0,0
.set cie,cie+1
.endr
.endm
.text
.set at,0
.rept 512
load %at
.set at,at+1
.endr
.set at,0
.set cie,0
.rept 2000
cies %at
.set at,at+1
.endr
A
frames=$((24 * 8 * 2000)); limit=$(((1 << 31) - 0x400000 - (64 << 20)))
cat > entry.s <<A
.section .note.GNU-stack,"",@progbits
.text
.globl _start
_start: mov \$42,%edi
mov \$60,%eax
syscall
.bss
.zero $((limit - frames + frames / 16))
A
clang -c frames.s -o frames.o; clang -c entry.s -o entry.o
for lanes in 1 2 3 4 8; do
    for ((i = 0; i < rounds; i += 1)); do
        "$ld" --lanes $lanes -static -o out entry.o frames.o
        echo "lanes $lanes sha256 $(sha256sum < out | cut -c1-12) .got $(size -A out | awk '/^\.got /{print $2}')"
    done
done | sort | uniq -c
