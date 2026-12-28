
signatures.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <old_direct>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x40,%rsp
   9:	cvtss2sd %xmm0,%xmm1
   d:	movswl %di,%eax
  10:	mov    %rax,%rdi
  13:	movaps %xmm1,%xmm0
  16:	mov    $0x1,%eax
  1b:	call   20 <old_direct+0x20>
			1c: R_X86_64_PLT32	unprototyped-0x4
  20:	leave
  21:	ret
  22:	int3
  23:	int3
  24:	int3
  25:	int3
  26:	int3
  27:	int3
  28:	int3
  29:	int3
  2a:	int3
  2b:	int3
  2c:	int3
  2d:	int3
  2e:	int3
  2f:	int3

0000000000000030 <old_int>:
  30:	rex push %rbp
  32:	mov    %rsp,%rbp
  35:	sub    $0x40,%rsp
  39:	movsbl %dil,%eax
  3d:	mov    %rax,%rdi
  40:	mov    $0x0,%eax
  45:	call   4a <old_int+0x1a>
			46: R_X86_64_PLT32	integer_only-0x4
  4a:	leave
  4b:	ret
  4c:	int3
  4d:	int3
  4e:	int3
  4f:	int3

0000000000000050 <old_indirect>:
  50:	rex push %rbp
  52:	mov    %rsp,%rbp
  55:	sub    $0x40,%rsp
  59:	cvtss2sd %xmm0,%xmm1
  5d:	movswl %si,%eax
  60:	mov    %rdi,%r11
  63:	mov    %rax,%rdi
  66:	movaps %xmm1,%xmm0
  69:	mov    $0x1,%eax
  6e:	call   *%r11
  71:	leave
  72:	ret
  73:	int3
  74:	int3
  75:	int3
  76:	int3
  77:	int3
  78:	int3
  79:	int3
  7a:	int3
  7b:	int3
  7c:	int3
  7d:	int3
  7e:	int3
  7f:	int3

0000000000000080 <fixed_direct>:
  80:	rex push %rbp
  82:	mov    %rsp,%rbp
  85:	sub    $0x40,%rsp
  89:	cvtss2sd %xmm0,%xmm1
  8d:	movswl %di,%eax
  90:	mov    %rax,%rdi
  93:	movaps %xmm1,%xmm0
  96:	leave
  97:	jmp    9c <fixed_direct+0x1c>
			98: R_X86_64_PLT32	fixed-0x4
  9c:	int3
  9d:	int3
  9e:	int3
  9f:	int3

00000000000000a0 <fixed_indirect>:
  a0:	rex push %rbp
  a2:	mov    %rsp,%rbp
  a5:	sub    $0x40,%rsp
  a9:	cvtss2sd %xmm0,%xmm1
  ad:	movswl %si,%eax
  b0:	mov    %rdi,%r11
  b3:	mov    %rax,%rdi
  b6:	movaps %xmm1,%xmm0
  b9:	leave
  ba:	jmp    *%r11
  bd:	int3
  be:	int3
  bf:	int3

00000000000000c0 <var_direct>:
  c0:	rex push %rbp
  c2:	mov    %rsp,%rbp
  c5:	sub    $0x40,%rsp
  c9:	mov    $0x2a,%eax
  ce:	cvtss2sd %xmm0,%xmm1
  d2:	movswl %di,%esi
  d5:	mov    %rax,%rdi
  d8:	movaps %xmm1,%xmm0
  db:	mov    $0x1,%eax
  e0:	call   e5 <var_direct+0x25>
			e1: R_X86_64_PLT32	variadic-0x4
  e5:	leave
  e6:	ret
  e7:	int3
  e8:	int3
  e9:	int3
  ea:	int3
  eb:	int3
  ec:	int3
  ed:	int3
  ee:	int3
  ef:	int3

00000000000000f0 <var_indirect>:
  f0:	rex push %rbp
  f2:	mov    %rsp,%rbp
  f5:	sub    $0x40,%rsp
  f9:	mov    $0x2a,%eax
  fe:	cvtss2sd %xmm0,%xmm1
 102:	movswl %si,%ecx
 105:	mov    %rcx,%rsi
 108:	mov    %rdi,%r11
 10b:	mov    %rax,%rdi
 10e:	movaps %xmm1,%xmm0
 111:	mov    $0x1,%eax
 116:	call   *%r11
 119:	leave
 11a:	ret
