
base-0/decl0001.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <g>:
   0:	40 55                	rex push %rbp
   2:	48 89 e5             	mov    %rsp,%rbp
   5:	40 53                	rex push %rbx
   7:	48 83 ec 48          	sub    $0x48,%rsp
   b:	8b 07                	mov    (%rdi),%eax
   d:	8b 07                	mov    (%rdi),%eax
   f:	8b d8                	mov    %eax,%ebx
  11:	2b 1f                	sub    (%rdi),%ebx
  13:	48 8b 05 00 00 00 00 	mov    0x0(%rip),%rax        # 1a <g+0x1a>
  1a:	ff d0                	call   *%rax
  1c:	8b c8                	mov    %eax,%ecx
  1e:	03 d9                	add    %ecx,%ebx
  20:	48 8b c3             	mov    %rbx,%rax
  23:	48 8b 5d f8          	mov    -0x8(%rbp),%rbx
  27:	c9                   	leave
  28:	c3                   	ret
