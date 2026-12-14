Disassembly of section .text:

0000000000000090 <k_dboth>:
  90:	c5 f8 57 c0          	vxorps %xmm0,%xmm0,%xmm0
  94:	31 c0                	xor    %eax,%eax
  96:	eb 25                	jmp    bd <k_dboth+0x2d>
  98:	8b 0c 87             	mov    (%rdi,%rax,4),%ecx
  9b:	ba 03 00 00 00       	mov    $0x3,%edx
  a0:	41 b8 01 00 00 00    	mov    $0x1,%r8d
  a6:	85 c9                	test   %ecx,%ecx
  a8:	44 0f 4f c2          	cmovg  %edx,%r8d
  ac:	c5 f0 57 c9          	vxorps %xmm1,%xmm1,%xmm1
  b0:	c4 c1 73 2a c8       	vcvtsi2sd %r8d,%xmm1,%xmm1
  b5:	c5 fb 58 c1          	vaddsd %xmm1,%xmm0,%xmm0
  b9:	48 83 c0 01          	add    $0x1,%rax
  bd:	48 3b c6             	cmp    %rsi,%rax
  c0:	7c d6                	jl     98 <k_dboth+0x8>
  c2:	c3                   	ret
