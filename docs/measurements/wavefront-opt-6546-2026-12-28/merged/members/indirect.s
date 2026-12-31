
members2.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <named>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x50,%rsp
   9:	mov    %rdi,-0x8(%rbp)
   d:	mov    -0x8(%rbp),%rax
  11:	mov    (%rax),%rcx
  14:	mov    (%rcx),%rax
  17:	mov    (%rax),%ecx
  19:	mov    %rcx,%rax
  1c:	leave
  1d:	ret
  1e:	int3
  1f:	int3

0000000000000020 <spelled>:
  20:	rex push %rbp
  22:	mov    %rsp,%rbp
  25:	sub    $0x50,%rsp
  29:	mov    %rdi,-0x8(%rbp)
  2d:	mov    -0x8(%rbp),%rax
  31:	mov    (%rax),%rcx
  34:	mov    (%rcx),%rax
  37:	mov    (%rax),%ecx
  39:	mov    %rcx,%rax
  3c:	leave
  3d:	ret
