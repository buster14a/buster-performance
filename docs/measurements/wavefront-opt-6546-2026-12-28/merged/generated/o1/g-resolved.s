   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	rex push %rbx
   7:	sub    $0x48,%rsp
   b:	mov    (%rdi),%eax
   d:	mov    (%rdi),%eax
   f:	mov    (%rdi),%ecx
  11:	mov    %eax,%ebx
  13:	sub    %ecx,%ebx
  15:	mov    0x0(%rip),%rax        # 1c <g+0x1c>
			18: R_X86_64_PC32	callback-0x4
  1c:	call   *%rax
  1e:	mov    %eax,%ecx
  20:	add    %ecx,%ebx
  22:	mov    %rbx,%rax
  25:	mov    -0x8(%rbp),%rbx
  29:	leave
  2a:	ret
