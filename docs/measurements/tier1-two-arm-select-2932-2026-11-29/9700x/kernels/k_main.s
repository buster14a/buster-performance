
k_main.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <k_null>:
   0:	mov    %edi,%eax
   2:	xor    %esi,%eax
   4:	ret
   5:	int3
   6:	int3
   7:	int3
   8:	int3
   9:	int3
   a:	int3
   b:	int3
   c:	int3
   d:	int3
   e:	int3
   f:	int3

0000000000000010 <k_best>:
  10:	mov    $0xffffffff,%eax
  15:	xor    %ecx,%ecx
  17:	jmp    2f <k_best+0x1f>
  19:	movsd  (%rdi,%rcx,8),%xmm1
  1e:	ucomisd %xmm0,%xmm1
  22:	mov    %eax,%r11d
  25:	cmove  %ecx,%eax
  28:	cmovp  %r11d,%eax
  2c:	add    $0x1,%ecx
  2f:	cmp    %esi,%ecx
  31:	jl     19 <k_best+0x9>
  33:	ret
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

0000000000000040 <k_equal>:
  40:	xor    %eax,%eax
  42:	xor    %ecx,%ecx
  44:	jmp    68 <k_equal+0x28>
  46:	movsd  (%rdi,%rcx,8),%xmm1
  4b:	mov    $0x5,%edx
  50:	mov    $0x1,%r8d
  56:	ucomisd %xmm0,%xmm1
  5a:	cmovne %r8,%rdx
  5e:	cmovp  %r8,%rdx
  62:	add    %rdx,%rax
  65:	add    $0x1,%ecx
  68:	cmp    %esi,%ecx
  6a:	jl     46 <k_equal+0x6>
  6c:	ret
  6d:	int3
  6e:	int3
  6f:	int3

0000000000000070 <k_sum>:
  70:	xor    %eax,%eax
  72:	xor    %r8d,%r8d
  75:	jmp    93 <k_sum+0x23>
  77:	movsd  (%rdi,%r8,8),%xmm1
  7d:	ucomisd %xmm0,%xmm1
  81:	mov    %rdx,%r9
  84:	cmovne %rcx,%r9
  88:	cmovp  %rcx,%r9
  8c:	add    %r9,%rax
  8f:	add    $0x1,%r8d
  93:	cmp    %esi,%r8d
  96:	jl     77 <k_sum+0x7>
  98:	ret
  99:	int3
  9a:	int3
  9b:	int3
  9c:	int3
  9d:	int3
  9e:	int3
  9f:	int3

00000000000000a0 <k_lt>:
  a0:	ucomisd %xmm0,%xmm1
  a4:	mov    %esi,%eax
  a6:	cmova  %edi,%eax
  a9:	ret
  aa:	int3
  ab:	int3
  ac:	int3
  ad:	int3
  ae:	int3
  af:	int3

00000000000000b0 <k_eq>:
  b0:	ucomisd %xmm1,%xmm0
  b4:	mov    %edi,%eax
  b6:	cmovne %esi,%eax
  b9:	cmovp  %esi,%eax
  bc:	ret
  bd:	int3
  be:	int3
  bf:	int3

00000000000000c0 <k_ne>:
  c0:	ucomiss %xmm1,%xmm0
  c3:	mov    %esi,%eax
  c5:	cmovne %edi,%eax
  c8:	cmovp  %edi,%eax
  cb:	ret
