  10:	push   %rbx
  11:	mov    (%rdi),%eax
  13:	mov    (%rdi),%ebx
  15:	mov    (%rdi),%eax
  17:	sub    %eax,%ebx
  19:	call   *0x0(%rip)        # 1f <g+0xf>
			1b: R_X86_64_PC32	callback-0x4
  1f:	add    %ebx,%eax
  21:	pop    %rbx
  22:	ret
