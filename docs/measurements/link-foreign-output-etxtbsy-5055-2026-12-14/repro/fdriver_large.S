.section .text.start,"ax",@progbits
.globl _start
.type _start,@function
_start:
mov $42,%edi
mov $60,%eax
syscall
.size _start,.-_start
.section .rodata.large,"a",@progbits
.globl driver_large
driver_large:
.zero 6291456
.section .note.GNU-stack,"",@progbits
