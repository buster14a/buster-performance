Disassembly of section .text:

0000000000000000 <right>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	rex push %rbx
   7:	push   %r13
   9:	push   %r14
   b:	sub    $0x48,%rsp
   f:	mov    %rdi,%rbx
  12:	mov    %rsi,%r13
  15:	mov    %rdx,%r14
  18:	mov    $0x1,%edi
  1d:	call   22 <right+0x22>
			1e: R_X86_64_PLT32	sample-0x4
  22:	test   %rbx,%rbx
  25:	je     46 <right+0x46>
  27:	mov    %rbx,%rdi
  2a:	sub    $0x1,%rdi
  2e:	mov    %r13,%rdx
  31:	mov    %r14,%rsi
  34:	mov    -0x8(%rbp),%rbx
  38:	mov    -0x10(%rbp),%r13
  3c:	mov    -0x18(%rbp),%r14
  40:	leave
  41:	jmp    46 <right+0x46>
			42: R_X86_64_PLT32	left-0x4
  46:	imul   $0x64,%r13,%rax
  4a:	add    %r14,%rax
  4d:	mov    -0x8(%rbp),%rbx
  51:	mov    -0x10(%rbp),%r13
  55:	mov    -0x18(%rbp),%r14
  59:	leave
  5a:	ret
  5b:	int3
  5c:	int3
  5d:	int3
  5e:	int3
  5f:	int3

0000000000000060 <left>:
  60:	rex push %rbp
  62:	mov    %rsp,%rbp
  65:	rex push %rbx
  67:	push   %r13
  69:	push   %r14
  6b:	sub    $0x48,%rsp
  6f:	mov    %rdi,%rbx
  72:	mov    %rsi,%r13
  75:	mov    %rdx,%r14
  78:	mov    $0x0,%edi
  7d:	call   82 <left+0x22>
			7e: R_X86_64_PLT32	sample-0x4
  82:	test   %rbx,%rbx
  85:	je     a6 <left+0x46>
  87:	mov    %rbx,%rdi
  8a:	sub    $0x1,%rdi
  8e:	mov    %r13,%rdx
  91:	mov    %r14,%rsi
  94:	mov    -0x8(%rbp),%rbx
  98:	mov    -0x10(%rbp),%r13
  9c:	mov    -0x18(%rbp),%r14
  a0:	leave
  a1:	jmp    a6 <left+0x46>
			a2: R_X86_64_PLT32	right-0x4
  a6:	imul   $0x64,%r13,%rax
  aa:	add    %r14,%rax
  ad:	mov    -0x8(%rbp),%rbx
  b1:	mov    -0x10(%rbp),%r13
  b5:	mov    -0x18(%rbp),%r14
  b9:	leave
  ba:	ret
  bb:	int3
  bc:	int3
  bd:	int3
  be:	int3
  bf:	int3

00000000000000c0 <around>:
  c0:	rex push %rbp
  c2:	mov    %rsp,%rbp
  c5:	rex push %rbx
  c7:	push   %r13
  c9:	push   %r14
  cb:	push   %r15
  cd:	push   %r12
  cf:	sub    $0x88,%rsp
  d6:	mov    %r8,-0x40(%rbp)
  da:	mov    %r9,-0x50(%rbp)
  de:	mov    0x10(%rbp),%rax
  e2:	mov    %rax,-0x60(%rbp)
  e6:	mov    %rdi,%rbx
  e9:	mov    %rsi,%r13
  ec:	mov    %rdx,%r14
  ef:	mov    %rcx,%r15
  f2:	mov    0x18(%rbp),%r12
  f6:	mov    $0x2,%edi
  fb:	call   100 <around+0x40>
			fc: R_X86_64_PLT32	sample-0x4
 100:	test   %rbx,%rbx
 103:	je     148 <around+0x88>
 105:	mov    %rbx,%rdi
 108:	sub    $0x1,%rdi
 10c:	mov    0x0(%rip),%rax        # 113 <around+0x53>
			10f: R_X86_64_PC32	step-0x4
 113:	mov    %r12,0x10(%rbp)
 117:	mov    %r13,0x18(%rbp)
 11b:	mov    %r15,%rdx
 11e:	mov    %r14,%rsi
 121:	mov    -0x40(%rbp),%rcx
 125:	mov    -0x50(%rbp),%r8
 129:	mov    -0x60(%rbp),%r9
 12d:	mov    %rax,%r11
 130:	mov    -0x8(%rbp),%rbx
 134:	mov    -0x10(%rbp),%r13
 138:	mov    -0x18(%rbp),%r14
 13c:	mov    -0x20(%rbp),%r15
 140:	mov    -0x28(%rbp),%r12
 144:	leave
 145:	jmp    *%r11
 148:	imul   $0xa,%r13,%rax
 14c:	add    %r14,%rax
 14f:	imul   $0xa,%rax,%rcx
 153:	add    %r15,%rcx
 156:	imul   $0xa,%rcx,%rax
 15a:	add    -0x40(%rbp),%rax
 15e:	imul   $0xa,%rax,%rcx
 162:	add    -0x50(%rbp),%rcx
 166:	imul   $0xa,%rcx,%rax
 16a:	add    -0x60(%rbp),%rax
 16e:	imul   $0xa,%rax,%rcx
 172:	add    %r12,%rcx
 175:	mov    %rcx,%rax
 178:	mov    -0x8(%rbp),%rbx
 17c:	mov    -0x10(%rbp),%r13
 180:	mov    -0x18(%rbp),%r14
 184:	mov    -0x20(%rbp),%r15
 188:	mov    -0x28(%rbp),%r12
 18c:	leave
 18d:	ret
 18e:	int3
 18f:	int3

0000000000000190 <drive>:
 190:	rex push %rbp
 192:	mov    %rsp,%rbp
 195:	rex push %rbx
 197:	push   %r13
 199:	push   %r14
 19b:	push   %r15
 19d:	push   %r12
 19f:	sub    $0x98,%rsp
 1a6:	mov    %rdi,-0x40(%rbp)
 1aa:	mov    %r8,-0x50(%rbp)
 1ae:	mov    %r9,-0x60(%rbp)
 1b2:	mov    0x10(%rbp),%rax
 1b6:	mov    %rax,-0x70(%rbp)
 1ba:	mov    %rsi,%r13
 1bd:	mov    %rdx,%r14
 1c0:	mov    %rcx,%r15
 1c3:	mov    0x18(%rbp),%rbx
 1c7:	mov    0x20(%rbp),%r12
 1cb:	mov    $0x3,%edi
 1d0:	call   1d5 <drive+0x45>
			1d1: R_X86_64_PLT32	sample-0x4
 1d5:	mov    %rbx,0x10(%rbp)
 1d9:	mov    %r12,0x18(%rbp)
 1dd:	mov    %r15,%rdx
 1e0:	mov    %r14,%rsi
 1e3:	mov    %r13,%rdi
 1e6:	mov    -0x50(%rbp),%rcx
 1ea:	mov    -0x60(%rbp),%r8
 1ee:	mov    -0x70(%rbp),%r9
 1f2:	mov    -0x40(%rbp),%r11
 1f6:	mov    -0x8(%rbp),%rbx
 1fa:	mov    -0x10(%rbp),%r13
 1fe:	mov    -0x18(%rbp),%r14
 202:	mov    -0x20(%rbp),%r15
 206:	mov    -0x28(%rbp),%r12
 20a:	leave
 20b:	jmp    *%r11
 20e:	int3
 20f:	int3

0000000000000210 <floating>:
 210:	rex push %rbp
 212:	mov    %rsp,%rbp
 215:	sub    $0x50,%rsp
 219:	movsd  0x10(%rbp),%xmm8
 21f:	movsd  0x18(%rbp),%xmm9
 225:	movsd  %xmm1,0x10(%rbp)
 22a:	movsd  %xmm0,0x18(%rbp)
 22f:	movaps %xmm9,%xmm0
 233:	movaps %xmm8,%xmm1
 237:	xorps  %xmm2,%xmm7
 23a:	xorps  %xmm7,%xmm2
 23d:	xorps  %xmm2,%xmm7
 240:	xorps  %xmm3,%xmm6
 243:	xorps  %xmm6,%xmm3
 246:	xorps  %xmm3,%xmm6
 249:	xorps  %xmm4,%xmm5
 24c:	xorps  %xmm5,%xmm4
 24f:	xorps  %xmm4,%xmm5
 252:	mov    %rdi,%r11
 255:	leave
 256:	jmp    *%r11
 259:	int3
 25a:	int3
 25b:	int3
 25c:	int3
 25d:	int3
 25e:	int3
 25f:	int3

0000000000000260 <transfer>:
 260:	rex push %rbp
 262:	mov    %rsp,%rbp
 265:	sub    $0x40,%rsp
 269:	leave
 26a:	jmp    26f <transfer+0xf>
			26b: R_X86_64_PLT32	raise_from_cpp-0x4
 26f:	int3

0000000000000270 <relay>:
 270:	rex push %rbp
 272:	mov    %rsp,%rbp
 275:	sub    $0x40,%rsp
 279:	test   %rsi,%rsi
 27c:	je     288 <relay+0x18>
 27e:	mov    %rdi,%r11
 281:	mov    %rsi,%rdi
 284:	leave
 285:	jmp    *%r11
 288:	mov    $0x3,%eax
 28d:	leave
 28e:	ret
 28f:	int3

0000000000000290 <outer>:
 290:	rex push %rbp
 292:	mov    %rsp,%rbp
 295:	rex push %rbx
 297:	sub    $0x48,%rsp
 29b:	mov    %rsi,%rbx
 29e:	mov    %rbx,%rsi
 2a1:	call   2a6 <outer+0x16>
			2a2: R_X86_64_PLT32	relay-0x4
 2a6:	add    %rbx,%rax
 2a9:	mov    -0x8(%rbp),%rbx
 2ad:	leave
 2ae:	ret
