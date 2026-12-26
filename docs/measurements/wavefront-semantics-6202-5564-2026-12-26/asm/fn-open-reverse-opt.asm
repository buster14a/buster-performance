
fn-open-reverse-opt.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <g>:
   0:	40 55                	rex push rbp
   2:	48 89 e5             	mov    rbp,rsp
   5:	48 83 ec 40          	sub    rsp,0x40
   9:	f2 0f 10 0d 00 00 00 00 	movsd  xmm1,QWORD PTR [rip+0x0]        # 11 <g+0x11>	d: R_X86_64_PC32	.rodata-0x4
  11:	66 0f 2e c1          	ucomisd xmm0,xmm1
  15:	0f 9b c0             	setnp  al
  18:	74 05                	je     1f <g+0x1f>
  1a:	b8 00 00 00 00       	mov    eax,0x0
  1f:	0f b6 c8             	movzx  ecx,al
  22:	48 8b c1             	mov    rax,rcx
  25:	c9                   	leave
  26:	c3                   	ret
  27:	cc                   	int3
  28:	cc                   	int3
  29:	cc                   	int3
  2a:	cc                   	int3
  2b:	cc                   	int3
  2c:	cc                   	int3
  2d:	cc                   	int3
  2e:	cc                   	int3
  2f:	cc                   	int3

0000000000000030 <main>:
  30:	40 55                	rex push rbp
  32:	48 89 e5             	mov    rbp,rsp
  35:	48 83 ec 50          	sub    rsp,0x50
  39:	48 8d 05 00 00 00 00 	lea    rax,[rip+0x0]        # 40 <main+0x10>	3c: R_X86_64_PC32	g-0x4
  40:	48 8d 0d 00 00 00 00 	lea    rcx,[rip+0x0]        # 47 <main+0x17>	43: R_X86_64_PC32	g-0x4
  47:	c7 45 f8 00 00 00 00 	mov    DWORD PTR [rbp-0x8],0x0
  4e:	8b 55 f8             	mov    edx,DWORD PTR [rbp-0x8]
  51:	85 d2                	test   edx,edx
  53:	74 05                	je     5a <main+0x2a>
  55:	48 8b d1             	mov    rdx,rcx
  58:	eb 06                	jmp    60 <main+0x30>
  5a:	48 8b c8             	mov    rcx,rax
  5d:	48 8b d1             	mov    rdx,rcx
  60:	b8 03 00 00 00       	mov    eax,0x3
  65:	0f 57 c0             	xorps  xmm0,xmm0
  68:	f2 0f 2a c0          	cvtsi2sd xmm0,eax
  6c:	ff d2                	call   rdx
  6e:	c9                   	leave
  6f:	c3                   	ret
