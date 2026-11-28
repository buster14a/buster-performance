
/tmp/buster-3479-distance/distance-x86-64.o:     file format elf64-x86-64


Disassembly of section .text:

00000000000001b0 <k_add_i32>:
 1b0:	xor    eax,eax
 1b2:	cmp    rcx,0x4
 1b6:	jb     298 <k_add_i32+0xe8>
 1bc:	mov    r8,rdi
 1bf:	mov    r9,rsi
 1c2:	mov    r10,rdx
 1c5:	mov    rax,rcx
 1c8:	and    rax,0xfffffffffffffffc
 1cc:	mov    QWORD PTR [rsp-0x18],rdx
 1d1:	movabs rdx,0x100000000000000
 1db:	cmp    rax,rdx
 1de:	mov    edx,0x0
 1e3:	setb   dl
 1e6:	mov    QWORD PTR [rsp-0x20],rsi
 1eb:	mov    rsi,r8
 1ee:	mov    QWORD PTR [rsp-0x28],rdi
 1f3:	mov    rdi,rsi
 1f6:	mov    QWORD PTR [rsp-0x10],r8
 1fb:	mov    r8,rax
 1fe:	shl    r8,0x2
 202:	mov    QWORD PTR [rsp-0x8],r9
 207:	sub    r9,rdi
 20a:	lea    rdi,[r8+r8*1]
 20e:	neg    rdi
 211:	sub    r9,r8
 214:	cmp    r9,rdi
 217:	mov    r9d,0x0
 21d:	setbe  r9b
 221:	and    edx,r9d
 224:	mov    r9,r10
 227:	sub    r9,rsi
 22a:	sub    r9,r8
 22d:	xor    esi,esi
 22f:	cmp    r9,rdi
 232:	setbe  sil
 236:	and    edx,esi
 238:	test   edx,edx
 23a:	jne    24f <k_add_i32+0x9f>
 23c:	mov    rdi,QWORD PTR [rsp-0x28]
 241:	mov    rsi,QWORD PTR [rsp-0x20]
 246:	mov    rdx,QWORD PTR [rsp-0x18]
 24b:	xor    eax,eax
 24d:	jmp    298 <k_add_i32+0xe8>
 24f:	mov    r8,QWORD PTR [rsp-0x10]
 254:	mov    r9,QWORD PTR [rsp-0x8]
 259:	xor    edx,edx
 25b:	movups xmm0,XMMWORD PTR [r9+rdx*4]
 260:	movups xmm1,XMMWORD PTR [r10+rdx*4]
 265:	paddd  xmm1,xmm0
 269:	movups XMMWORD PTR [r8+rdx*4],xmm1
 26e:	add    rdx,0x4
 272:	cmp    rdx,rax
 275:	jb     25b <k_add_i32+0xab>
 277:	mov    rdi,QWORD PTR [rsp-0x28]
 27c:	mov    rsi,QWORD PTR [rsp-0x20]
 281:	mov    rdx,QWORD PTR [rsp-0x18]
 286:	jmp    298 <k_add_i32+0xe8>
 288:	mov    r8d,DWORD PTR [rsi+rax*4]
 28c:	add    r8d,DWORD PTR [rdx+rax*4]
 290:	mov    DWORD PTR [rdi+rax*4],r8d
 294:	add    rax,0x1
 298:	cmp    rax,rcx
 29b:	jb     288 <k_add_i32+0xd8>
 29d:	ret
