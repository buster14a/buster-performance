
follow-1-0-default-0.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <drop_top>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x40,%rsp
   9:	mov    (%rdi),%eax
   b:	mov    $0x1,%eax
  10:	leave
  11:	ret
  12:	int3
  13:	int3
  14:	int3
  15:	int3
  16:	int3
  17:	int3
  18:	int3
  19:	int3
  1a:	int3
  1b:	int3
  1c:	int3
  1d:	int3
  1e:	int3
  1f:	int3

0000000000000020 <drop_nested>:
  20:	rex push %rbp
  22:	mov    %rsp,%rbp
  25:	sub    $0x40,%rsp
  29:	mov    (%rdi),%eax
  2b:	mov    $0x1,%eax
  30:	leave
  31:	ret
  32:	int3
  33:	int3
  34:	int3
  35:	int3
  36:	int3
  37:	int3
  38:	int3
  39:	int3
  3a:	int3
  3b:	int3
  3c:	int3
  3d:	int3
  3e:	int3
  3f:	int3

0000000000000040 <drop_link>:
  40:	rex push %rbp
  42:	mov    %rsp,%rbp
  45:	sub    $0x40,%rsp
  49:	mov    0x8(%rdi),%rax
  4d:	mov    $0x1,%eax
  52:	leave
  53:	ret
  54:	int3
  55:	int3
  56:	int3
  57:	int3
  58:	int3
  59:	int3
  5a:	int3
  5b:	int3
  5c:	int3
  5d:	int3
  5e:	int3
  5f:	int3

0000000000000060 <drop_plain>:
  60:	rex push %rbp
  62:	mov    %rsp,%rbp
  65:	sub    $0x40,%rsp
  69:	mov    $0x1,%eax
  6e:	leave
  6f:	ret

0000000000000070 <read_pair>:
  70:	rex push %rbp
  72:	mov    %rsp,%rbp
  75:	sub    $0x40,%rsp
  79:	mov    (%rdi),%eax
  7b:	mov    (%rdi),%ecx
  7d:	cmp    %ecx,%eax
  7f:	sete   %al
  82:	movzbl %al,%ecx
  85:	mov    %rcx,%rax
  88:	leave
  89:	ret
  8a:	int3
  8b:	int3
  8c:	int3
  8d:	int3
  8e:	int3
  8f:	int3

0000000000000090 <write_pair>:
  90:	rex push %rbp
  92:	mov    %rsp,%rbp
  95:	sub    $0x40,%rsp
  99:	movl   $0x1,(%rdi)
  9f:	movl   $0x2,(%rdi)
  a5:	leave
  a6:	ret
