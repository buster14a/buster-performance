   c:	push   %rbx
   d:	mov    (%rdi),%eax
   f:	mov    (%rdi),%ebx
  11:	mov    (%rdi),%eax
  13:	sub    %eax,%ebx
  15:	call   *0x0(%rip)        # 1b <g+0xf>
			17: R_X86_64_PC32	callback-0x4
  1b:	add    %ebx,%eax
  1d:	pop    %rbx
  1e:	ret
