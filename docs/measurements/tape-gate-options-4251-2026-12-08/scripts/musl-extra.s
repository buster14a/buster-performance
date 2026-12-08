# Pieces Zig's copy of musl leaves out (Zig supplies them), shared by every config's libc.a: memcpy and memmove
# (musl's own are assembly too), and musl's x87 fabsl.s and fmodl.s.
.text
.global memcpy
.type memcpy,@function
memcpy:
	mov %rdi,%rax
	mov %rdx,%rcx
	rep movsb
	ret
.global memmove
.type memmove,@function
memmove:
	mov %rdi,%rax
	mov %rdx,%rcx
	mov %rdi,%r8
	sub %rsi,%r8
	cmp %rdx,%r8
	jb 1f
	rep movsb
	ret
1:	lea -1(%rdi,%rdx),%rdi
	lea -1(%rsi,%rdx),%rsi
	std
	rep movsb
	cld
	ret
.global fabsl
.type fabsl,@function
fabsl:
	fldt 8(%rsp)
	fabs
	ret
.global fmodl
.type fmodl,@function
fmodl:
	fldt 24(%rsp)
	fldt 8(%rsp)
2:	fprem
	fnstsw %ax
	testb $4,%ah
	jnz 2b
	fstp %st(1)
	ret
.section .note.GNU-stack,"",@progbits
