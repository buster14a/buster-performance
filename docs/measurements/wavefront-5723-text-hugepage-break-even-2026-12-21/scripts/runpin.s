# Pin this process to CPU 2, then exec the program given in argv (no libc; ~two syscalls of overhead).
    .text
    .globl _start
    .type _start,@function
_start:
    movq %rsp, %rbx
    movq (%rbx), %rax
    subq $16, %rsp
    movq $4, (%rsp)
    movq $0, 8(%rsp)
    xorl %edi, %edi
    movl $8, %esi
    movq %rsp, %rdx
    movl $203, %eax
    syscall
    addq $16, %rsp
    movq 16(%rbx), %rdi
    leaq 16(%rbx), %rsi
    movq (%rbx), %rax
    leaq 16(%rbx,%rax,8), %rdx
    movl $59, %eax
    syscall
    movl $60, %eax
    movl $127, %edi
    syscall
    .size _start, .-_start
    .section .note.GNU-stack,"",@progbits
