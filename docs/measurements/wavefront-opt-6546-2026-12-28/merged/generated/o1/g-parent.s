   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	rex push %rbx
   7:	sub    $0x48,%rsp
   b:	mov    (%rdi),%eax
   d:	mov    (%rdi),%eax
   f:	mov    %eax,%ebx
  11:	sub    (%rdi),%ebx
  13:	mov    0x0(%rip),%rax        # 1a <g+0x1a>
			16: R_X86_64_PC32	callback-0x4
  1a:	call   *%rax
  1c:	mov    %eax,%ecx
  1e:	add    %ecx,%ebx
  20:	mov    %rbx,%rax
  23:	mov    -0x8(%rbp),%rbx
  27:	leave
  28:	ret
