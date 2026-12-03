.section .rodata
bytes: .ascii "Wikipedia"
.text
.globl _start
.type _start,@function
_start:
    mov $1,%edi
    lea bytes(%rip),%rsi
    mov $9,%edx
    call adler32
    cmp $0x11e60398,%eax
    sete %dil
    movzbl %dil,%edi
    add $36,%edi
    mov $60,%eax
    syscall
.size _start,.-_start
.section .note.GNU-stack,"",@progbits
