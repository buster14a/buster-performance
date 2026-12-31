
head-0/decl0001.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <g>:
   0:	40 55                	rex push %rbp
   2:	48 89 e5             	mov    %rsp,%rbp
   5:	40 53                	rex push %rbx
   7:	48 83 ec 48          	sub    $0x48,%rsp
   b:	8b 07                	mov    (%rdi),%eax
   d:	8b 07                	mov    (%rdi),%eax
   f:	8b 0f                	mov    (%rdi),%ecx
  11:	8b d8                	mov    %eax,%ebx
  13:	2b d9                	sub    %ecx,%ebx
  15:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 1c <g+0x1c>
  1c:	ff d0                	call   *%rax
  1e:	8b c8                	mov    %eax,%ecx
  20:	03 d9                	add    %ecx,%ebx
  22:	48 8b c3             	mov    %rbx,%rax
  25:	48 8b 5d f8          	mov    -0x8(%rbp),%rbx
  29:	c9                   	leave
  2a:	c3                   	ret
