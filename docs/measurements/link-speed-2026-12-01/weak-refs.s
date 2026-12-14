.data
.balign 8
.globl first_pointer
first_pointer:
.altmacro
.macro pointer number
    .weak hook_\number
    .type hook_\number,@function
    .quad hook_\number
.endm
.set index,0
.rept count
    pointer %index
    .set index,index+1
.endr
.globl last_pointer
last_pointer:
.section .note.GNU-stack,"",@progbits
