    .section .rodata.str1.1,"aMS",@progbits,1
.Lone:
    .asciz "first of a"
.Ltwo:
    .asciz "shared"
    .text
    .globl f
f:
    leaq .Ltwo(%rip), %rdi
    jmp puts@PLT
    .section .note.GNU-stack,"",@progbits
