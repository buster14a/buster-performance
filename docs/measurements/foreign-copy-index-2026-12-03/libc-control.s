.text
.globl _start
.type _start,@function
_start:
    mov stdout(%rip), %rax
    test %rax, %rax
    jz .Lfail
    mov stderr(%rip), %rcx
    test %rcx, %rcx
    jz .Lfail
    cmp %rcx, %rax
    je .Lfail
    cmpl $1, optind(%rip)
    jne .Lfail
    lea environ(%rip), %rax
    lea __environ(%rip), %rcx
    cmp %rax, %rcx
    jne .Lfail
    xor %edi, %edi
    jmp .Lexit
.Lfail:
    mov $1, %edi
.Lexit:
    mov $60, %eax
    syscall
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
