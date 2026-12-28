# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
.text
.type f4,@function
.type f1,@function
.type f3,@function
.type f5,@function
f4: call f3
mov $20,%eax
ret
.fill 5,1,0x90
f3: call f5
mov $18,%eax
ret
.fill 1,1,0x90
f1: call f3
mov $18,%eax
ret
.fill 9,1,0x90
f5: call f4
mov $20,%eax
ret
.weak alias
.set alias,f4
.section .rodata
lit0: .byte 7
lit1: .byte 9
.data
s4: .quad lit0
s3: .quad lit1
s1: .quad lit0
s5: .quad lit1
.bss
.zero 16
