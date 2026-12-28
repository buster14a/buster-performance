Disassembly of section .text:

0000000000000000 <flash_pair_a>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x40,%rsp
   9:	test   %rdi,%rdi
   c:	jne    2a <flash_pair_a+0x2a>
   e:	movabs $0x9e3779b97f4a7c15,%rax
  18:	mov    %rsi,%r8
  1b:	imul   %rax,%r8
  1f:	add    %rdx,%r8
  22:	add    %rcx,%r8
  25:	mov    %r8,%rax
  28:	leave
  29:	ret
  2a:	mov    %rdi,%rax
  2d:	sub    $0x1,%rax
  31:	lea    0x1(%rcx),%r8
  35:	mov    %rsi,%rcx
  38:	mov    %rdx,%rsi
  3b:	mov    %r8,%rdx
  3e:	mov    %rax,%rdi
  41:	leave
  42:	jmp    47 <flash_pair_a+0x47>
			43: R_X86_64_PLT32	flash_pair_b-0x4
  47:	int3
  48:	int3
  49:	int3
  4a:	int3
  4b:	int3
  4c:	int3
  4d:	int3
  4e:	int3
  4f:	int3

0000000000000050 <flash_pair_b>:
  50:	rex push %rbp
  52:	mov    %rsp,%rbp
  55:	sub    $0x40,%rsp
  59:	test   %rdi,%rdi
  5c:	jne    7a <flash_pair_b+0x2a>
  5e:	movabs $0xbf58476d1ce4e5b9,%rax
  68:	mov    %rdx,%r8
  6b:	imul   %rax,%r8
  6f:	mov    %rsi,%rax
  72:	add    %r8,%rax
  75:	add    %rcx,%rax
  78:	leave
  79:	ret
  7a:	mov    %rdi,%rax
  7d:	sub    $0x1,%rax
  81:	movabs $0x94d049bb133111eb,%r8
  8b:	mov    %rcx,%r9
  8e:	xor    %r8,%r9
  91:	mov    %rdx,%rcx
  94:	mov    %rsi,%rdx
  97:	mov    %r9,%rsi
  9a:	mov    %rax,%rdi
  9d:	leave
  9e:	jmp    a3 <flash_pair_b+0x53>
			9f: R_X86_64_PLT32	flash_pair_a-0x4
  a3:	int3
  a4:	int3
  a5:	int3
  a6:	int3
  a7:	int3
  a8:	int3
  a9:	int3
  aa:	int3
  ab:	int3
  ac:	int3
  ad:	int3
  ae:	int3
  af:	int3

00000000000000b0 <main>:
  b0:	rex push %rbp
  b2:	mov    %rsp,%rbp
  b5:	sub    $0x60,%rsp
  b9:	mov    $0x4c4b40,%r11d
  bf:	cmp    $0x1,%edi
  c2:	jle    e0 <main+0x30>
  c4:	mov    0x8(%rsi),%rdi
  c8:	mov    $0x0,%eax
  cd:	mov    %rax,%rcx
  d0:	mov    $0xa,%edx
  d5:	mov    %rcx,%rsi
  d8:	call   dd <main+0x2d>
			d9: R_X86_64_PLT32	strtoull-0x4
  dd:	mov    %rax,%r11
  e0:	mov    %r11,-0x10(%rbp)
  e4:	mov    $0x3,%esi
  e9:	mov    $0x5,%edx
  ee:	mov    $0x7,%ecx
  f3:	mov    %r11,%rdi
  f6:	call   fb <main+0x4b>
			f7: R_X86_64_PLT32	flash_pair_a-0x4
  fb:	mov    %rax,-0x20(%rbp)
  ff:	mov    $0x3,%esi
 104:	mov    $0x5,%edx
 109:	mov    $0x7,%ecx
 10e:	mov    -0x10(%rbp),%rdi
 112:	call   117 <main+0x67>
			113: R_X86_64_PLT32	flash_pair_b-0x4
 117:	mov    %rax,%rdx
 11a:	lea    0x0(%rip),%rdi        # 121 <main+0x71>
			11d: R_X86_64_PC32	.rodata-0x4
 121:	mov    -0x20(%rbp),%rsi
 125:	mov    $0x0,%eax
 12a:	call   12f <main+0x7f>
			12b: R_X86_64_PLT32	printf-0x4
 12f:	mov    $0x0,%eax
 134:	leave
 135:	ret
