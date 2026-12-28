00000000000000e0 <bridge>:
  e0:	push   %rsi
  e1:	push   %rdi
  e2:	sub    $0xc8,%rsp
  e9:	movaps %xmm15,0xb0(%rsp)
  f2:	movaps %xmm14,0xa0(%rsp)
  fb:	movaps %xmm13,0x90(%rsp)
 104:	movaps %xmm12,0x80(%rsp)
 10d:	movaps %xmm11,0x70(%rsp)
 113:	movaps %xmm10,0x60(%rsp)
 119:	movaps %xmm9,0x50(%rsp)
 11f:	movaps %xmm8,0x40(%rsp)
 125:	movaps %xmm7,0x30(%rsp)
 12a:	movaps %xmm6,0x20(%rsp)
 12f:	mov    %r9,%rax
 132:	mov    0x100(%rsp),%r9
 13a:	movups 0x108(%rsp),%xmm0
 142:	mov    0x118(%rsp),%r10
 14a:	mov    0x0(%rip),%rdi        # 151 <bridge+0x71>
			14d: R_X86_64_PC32	step-0x4
 151:	mov    %r10,0x10(%rsp)
 156:	movups %xmm0,(%rsp)
 15a:	mov    %rcx,%rsi
 15d:	mov    %r8,%rcx
 160:	mov    %rax,%r8
 163:	call   168 <bridge+0x88>
			164: R_X86_64_PLT32	drive-0x4
 168:	movaps 0x20(%rsp),%xmm6
 16d:	movaps 0x30(%rsp),%xmm7
 172:	movaps 0x40(%rsp),%xmm8
 178:	movaps 0x50(%rsp),%xmm9
 17e:	movaps 0x60(%rsp),%xmm10
 184:	movaps 0x70(%rsp),%xmm11
 18a:	movaps 0x80(%rsp),%xmm12
 193:	movaps 0x90(%rsp),%xmm13
 19c:	movaps 0xa0(%rsp),%xmm14
 1a5:	movaps 0xb0(%rsp),%xmm15
 1ae:	add    $0xc8,%rsp
 1b5:	pop    %rdi
 1b6:	pop    %rsi
 1b7:	ret
 1b8:	nopl   0x0(%rax,%rax,1)
