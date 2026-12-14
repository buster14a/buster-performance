.text
.globl _start
.type _start,@function
_start:
    xorl %edi,%edi
    leaq first_pointer(%rip),%rax
    cmpq $0,(%rax)
    jne failed
    cmpq $0,last_pointer-8(%rip)
    je done
failed:
    movl $1,%edi
done:
    movl $60,%eax
    syscall
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
