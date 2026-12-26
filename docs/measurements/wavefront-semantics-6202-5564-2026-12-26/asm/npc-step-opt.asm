
npc-step-opt.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <main>:
   0:	40 55                	rex push rbp
   2:	48 89 e5             	mov    rbp,rsp
   5:	48 83 ec 50          	sub    rsp,0x50
   9:	48 8d 45 f8          	lea    rax,[rbp-0x8]
   d:	c7 45 f8 07 00 00 00 	mov    DWORD PTR [rbp-0x8],0x7
  14:	c7 45 fc 09 00 00 00 	mov    DWORD PTR [rbp-0x4],0x9
  1b:	c7 45 f0 00 00 00 00 	mov    DWORD PTR [rbp-0x10],0x0
  22:	8b 4d f0             	mov    ecx,DWORD PTR [rbp-0x10]
  25:	85 c9                	test   ecx,ecx
  27:	74 0a                	je     33 <main+0x33>
  29:	b9 00 00 00 00       	mov    ecx,0x0
  2e:	48 8b d1             	mov    rdx,rcx
  31:	eb 06                	jmp    39 <main+0x39>
  33:	48 8b c8             	mov    rcx,rax
  36:	48 8b d1             	mov    rdx,rcx
  39:	48 8d 4a 01          	lea    rcx,[rdx+0x1]
  3d:	48 8d 50 04          	lea    rdx,[rax+0x4]
  41:	48 3b ca             	cmp    rcx,rdx
  44:	0f 94 c1             	sete   cl
  47:	0f b6 d1             	movzx  edx,cl
  4a:	48 8b c2             	mov    rax,rdx
  4d:	c9                   	leave
  4e:	c3                   	ret
