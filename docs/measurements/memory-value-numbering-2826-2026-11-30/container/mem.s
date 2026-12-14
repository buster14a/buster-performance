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
	movzbl 8(%rdi), %eax
	{load} mov %eax, %ecx
	cmp $3, %ecx
	jne .Lbuster.1.14
	cmpb $3, 8(%rsi)
	jne .Lbuster.1.14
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
.Lbuster.1.14:
	cmp $19, %eax
	jne .Lbuster.1.21
	cmpb $19, 8(%rsi)
	jne .Lbuster.1.21
	mov $1, %eax
	.cfi_remember_state
	add $8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_restore_state
.Lbuster.1.21:
	call g@PLT
	movslq %eax, %rax
	add $8, %rsp
	.cfi_def_cfa_offset 8
	ret
	.cfi_endproc
	.size f, 75
	.section .note.GNU-stack,"",@progbits
