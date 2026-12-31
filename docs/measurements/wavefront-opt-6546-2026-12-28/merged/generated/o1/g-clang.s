  10:	push   %rbx
  11:	mov    (%rdi),%eax
  13:	mov    (%rdi),%ebx
  15:	sub    (%rdi),%ebx
  17:	call   *0x0(%rip)        # 1d <g+0xd>
			19: R_X86_64_PC32	callback-0x4
  1d:	add    %ebx,%eax
  1f:	pop    %rbx
  20:	ret
