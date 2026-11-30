	.file "tag.c"
	.section .eh_frame,"a",@unwind
	.p2align 3
	.cfi_sections .eh_frame
	.section .text,"ax",@progbits
	.p2align 4, 0xcc
	.globl f
	.type f, @function
f:
	.cfi_startproc
	.cfi_same_value 3
	.cfi_same_value 6
	.cfi_same_value 12
	.cfi_same_value 13
	.cfi_same_value 14
	.cfi_same_value 15
	sub $8, %rsp
	.cfi_def_cfa_offset 16
	cmpb $3, 8(%rdi)
	jne .Lbuster.1.12
	cmpb $3, 8(%rsi)
	jne .Lbuster.1.12
	mov (%rdi), %rax
	add (%rsi), %rax
	mov %rax, (%rdx)
	movb $3, 8(%rdx)
	xor %eax, %eax
	.cfi_remember_state
	add $8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_restore_state
.Lbuster.1.12:
	cmpb $19, 8(%rdi)
	jne .Lbuster.1.19
	cmpb $19, 8(%rsi)
	jne .Lbuster.1.19
	mov $1, %eax
	.cfi_remember_state
	add $8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_restore_state
.Lbuster.1.19:
	call g@PLT
	movslq %eax, %rax
	add $8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_endproc
	.size f, 71
	.section .note.GNU-stack,"",@progbits
