.globl _start
.text
.type _start,@function
_start:
    call check
    mov %eax,%edi
    mov $60,%eax
    syscall
.size _start,.-_start
.section .rodata
.globl sample
.globl sample_end
sample:
.incbin "sample.zst"
sample_end:
.section .note.GNU-stack,"",@progbits
