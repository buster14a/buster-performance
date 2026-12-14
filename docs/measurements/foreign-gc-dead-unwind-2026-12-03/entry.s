.text
.globl _start
.type _start,@function
_start:
    mov $60,%eax
    mov $37,%edi
    syscall
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
