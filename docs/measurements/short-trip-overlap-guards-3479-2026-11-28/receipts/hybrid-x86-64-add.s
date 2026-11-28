
/tmp/buster-3479-distance/hybrid-x86-64.o:     file format elf64-x86-64


Disassembly of section .text:

00000000000001b0 <k_add_i32>:
 1b0:	push   rbx
 1b1:	push   rbp
 1b2:	push   r12
 1b4:	push   r13
 1b6:	push   r14
 1b8:	push   r15
 1ba:	xor    eax,eax
 1bc:	cmp    rcx,0x4
 1c0:	jb     2c2 <k_add_i32+0x112>
 1c6:	mov    r8,rdi
 1c9:	mov    r9,rsi
 1cc:	mov    r10,rdx
 1cf:	mov    rbx,rcx
 1d2:	and    rbx,0xfffffffffffffffc
 1d6:	mov    ebp,0x1
 1db:	movabs r12,0x100000000000000
 1e5:	cmp    rbx,r12
 1e8:	mov    r12d,0x0
 1ee:	setb   r12b
 1f2:	test   ebp,ebp
 1f4:	cmovne ebp,r12d
 1f8:	mov    r12,r8
 1fb:	mov    r13,r12
 1fe:	mov    r14,rbx
 201:	shl    r14,0x2
 205:	mov    r15,r9
 208:	mov    rax,rbx
 20b:	shl    rax,0x2
 20f:	mov    QWORD PTR [rsp-0x8],rdx
 214:	mov    rdx,r15
 217:	sub    rdx,r13
 21a:	sub    r13,r15
 21d:	cmp    rdx,r14
 220:	mov    edx,0x0
 225:	setae  dl
 228:	cmp    r13,rax
 22b:	mov    eax,0x0
 230:	setae  al
 233:	test   edx,edx
 235:	cmovne edx,eax
 238:	test   ebp,ebp
 23a:	mov    eax,ebp
 23c:	cmovne eax,edx
 23f:	mov    rdx,r12
 242:	mov    rbp,rbx
 245:	shl    rbp,0x2
 249:	mov    r12,r10
 24c:	mov    r13,rbx
 24f:	shl    r13,0x2
 253:	mov    r14,r12
 256:	sub    r14,rdx
 259:	sub    rdx,r12
 25c:	cmp    r14,rbp
 25f:	mov    ebp,0x0
 264:	setae  bpl
 268:	cmp    rdx,r13
 26b:	mov    edx,0x0
 270:	setae  dl
 273:	test   ebp,ebp
 275:	cmove  edx,ebp
 278:	test   eax,eax
 27a:	cmovne eax,edx
 27d:	test   eax,eax
 27f:	jne    28a <k_add_i32+0xda>
 281:	mov    rdx,QWORD PTR [rsp-0x8]
 286:	xor    eax,eax
 288:	jmp    2c2 <k_add_i32+0x112>
 28a:	mov    rax,rbx
 28d:	xor    edx,edx
 28f:	movups xmm0,XMMWORD PTR [r9+rdx*4]
 294:	movups xmm1,XMMWORD PTR [r10+rdx*4]
 299:	paddd  xmm1,xmm0
 29d:	movups XMMWORD PTR [r8+rdx*4],xmm1
 2a2:	add    rdx,0x4
 2a6:	cmp    rdx,rax
 2a9:	jb     28f <k_add_i32+0xdf>
 2ab:	mov    rdx,QWORD PTR [rsp-0x8]
 2b0:	jmp    2c2 <k_add_i32+0x112>
 2b2:	mov    r8d,DWORD PTR [rsi+rax*4]
 2b6:	add    r8d,DWORD PTR [rdx+rax*4]
 2ba:	mov    DWORD PTR [rdi+rax*4],r8d
 2be:	add    rax,0x1
 2c2:	cmp    rax,rcx
 2c5:	jb     2b2 <k_add_i32+0x102>
 2c7:	pop    r15
 2c9:	pop    r14
 2cb:	pop    r13
 2cd:	pop    r12
 2cf:	pop    rbp
 2d0:	pop    rbx
 2d1:	ret
