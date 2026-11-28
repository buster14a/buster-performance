Disassembly of section .text:

0000000000000090 <k_dboth>:
  90:	0f 57 c0             	xorps  %xmm0,%xmm0
  93:	31 c0                	xor    %eax,%eax
  95:	eb 24                	jmp    bb <k_dboth+0x2b>
  97:	8b 0c 87             	mov    (%rdi,%rax,4),%ecx
  9a:	ba 03 00 00 00       	mov    $0x3,%edx
  9f:	41 b8 01 00 00 00    	mov    $0x1,%r8d
  a5:	85 c9                	test   %ecx,%ecx
  a7:	44 0f 4f c2          	cmovg  %edx,%r8d
  ab:	0f 57 c9             	xorps  %xmm1,%xmm1
  ae:	f2 41 0f 2a c8       	cvtsi2sd %r8d,%xmm1
  b3:	f2 0f 58 c1          	addsd  %xmm1,%xmm0
  b7:	48 83 c0 01          	add    $0x1,%rax
  bb:	48 3b c6             	cmp    %rsi,%rax
  be:	7c d7                	jl     97 <k_dboth+0x7>
  c0:	c3                   	ret
