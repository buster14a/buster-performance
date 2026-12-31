
demand-1-0-default-0.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <drop_top>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x40,%rsp
   9:	mov    $0x1,%eax
   e:	leave
   f:	ret

0000000000000010 <drop_nested>:
  10:	rex push %rbp
  12:	mov    %rsp,%rbp
  15:	sub    $0x40,%rsp
  19:	mov    $0x1,%eax
  1e:	leave
  1f:	ret

0000000000000020 <drop_link>:
  20:	rex push %rbp
  22:	mov    %rsp,%rbp
  25:	sub    $0x40,%rsp
  29:	mov    $0x1,%eax
  2e:	leave
  2f:	ret

0000000000000030 <drop_plain>:
  30:	rex push %rbp
  32:	mov    %rsp,%rbp
  35:	sub    $0x40,%rsp
  39:	mov    $0x1,%eax
  3e:	leave
  3f:	ret

0000000000000040 <read_pair>:
  40:	rex push %rbp
  42:	mov    %rsp,%rbp
  45:	sub    $0x40,%rsp
  49:	mov    (%rdi),%eax
  4b:	mov    (%rdi),%ecx
  4d:	cmp    %ecx,%eax
  4f:	sete   %al
  52:	movzbl %al,%ecx
  55:	mov    %rcx,%rax
  58:	leave
  59:	ret
  5a:	int3
  5b:	int3
  5c:	int3
  5d:	int3
  5e:	int3
  5f:	int3

0000000000000060 <write_pair>:
  60:	rex push %rbp
  62:	mov    %rsp,%rbp
  65:	sub    $0x40,%rsp
  69:	movl   $0x1,(%rdi)
  6f:	movl   $0x2,(%rdi)
  75:	leave
  76:	ret
