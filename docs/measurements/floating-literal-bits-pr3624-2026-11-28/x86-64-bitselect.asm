Disassembly of section .text:

0000000000000090 <k_dboth>:
  90:	0f 57 c0             	xorps  %xmm0,%xmm0
  93:	31 c0                	xor    %eax,%eax
  95:	eb 2a                	jmp    c1 <k_dboth+0x31>
  97:	8b 0c 87             	mov    (%rdi,%rax,4),%ecx
  9a:	48 ba 00 00 00 00 00 	movabs $0x4008000000000000,%rdx
  a1:	00 08 40 
  a4:	49 b8 00 00 00 00 00 	movabs $0x3ff0000000000000,%r8
  ab:	00 f0 3f 
  ae:	85 c9                	test   %ecx,%ecx
  b0:	4c 0f 4f c2          	cmovg  %rdx,%r8
  b4:	66 49 0f 6e c8       	movq   %r8,%xmm1
  b9:	f2 0f 58 c1          	addsd  %xmm1,%xmm0
  bd:	48 83 c0 01          	add    $0x1,%rax
  c1:	48 3b c6             	cmp    %rsi,%rax
  c4:	7c d1                	jl     97 <k_dboth+0x7>
  c6:	c3                   	ret
