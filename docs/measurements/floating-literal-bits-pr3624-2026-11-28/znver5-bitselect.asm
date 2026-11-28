Disassembly of section .text:

0000000000000090 <k_dboth>:
  90:	c5 f8 57 c0          	vxorps %xmm0,%xmm0,%xmm0
  94:	31 c0                	xor    %eax,%eax
  96:	eb 2a                	jmp    c2 <k_dboth+0x32>
  98:	8b 0c 87             	mov    (%rdi,%rax,4),%ecx
  9b:	48 ba 00 00 00 00 00 	movabs $0x4008000000000000,%rdx
  a2:	00 08 40 
  a5:	49 b8 00 00 00 00 00 	movabs $0x3ff0000000000000,%r8
  ac:	00 f0 3f 
  af:	85 c9                	test   %ecx,%ecx
  b1:	4c 0f 4f c2          	cmovg  %rdx,%r8
  b5:	c4 c1 f9 6e c8       	vmovq  %r8,%xmm1
  ba:	c5 fb 58 c1          	vaddsd %xmm1,%xmm0,%xmm0
  be:	48 83 c0 01          	add    $0x1,%rax
  c2:	48 3b c6             	cmp    %rsi,%rax
  c5:	7c d1                	jl     98 <k_dboth+0x8>
  c7:	c3                   	ret
