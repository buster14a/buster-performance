
npc-step-cc.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <main>:
   0:	40 55                	rex push rbp
   2:	48 89 e5             	mov    rbp,rsp
   5:	40 53                	rex push rbx
   7:	48 81 ec 28 01 00 00 	sub    rsp,0x128
   e:	31 c0                	xor    eax,eax
  10:	48 89 45 d0          	mov    QWORD PTR [rbp-0x30],rax
  14:	c7 c0 07 00 00 00    	mov    eax,0x7
  1a:	89 45 d0             	mov    DWORD PTR [rbp-0x30],eax
  1d:	c7 c0 09 00 00 00    	mov    eax,0x9
  23:	89 45 d4             	mov    DWORD PTR [rbp-0x2c],eax
  26:	31 c0                	xor    eax,eax
  28:	89 45 c8             	mov    DWORD PTR [rbp-0x38],eax
  2b:	48 8d 5d d0          	lea    rbx,[rbp-0x30]
  2f:	44 8b 45 c8          	mov    r8d,DWORD PTR [rbp-0x38]
  33:	45 85 c0             	test   r8d,r8d
  36:	0f 84 08 00 00 00    	je     44 <main+0x44>
  3c:	45 31 c0             	xor    r8d,r8d
  3f:	e9 03 00 00 00       	jmp    47 <main+0x47>
  44:	49 89 d8             	mov    r8,rbx
  47:	49 83 c0 04          	add    r8,0x4
  4b:	4c 8d 4d d0          	lea    r9,[rbp-0x30]
  4f:	49 83 c1 04          	add    r9,0x4
  53:	4d 39 c8             	cmp    r8,r9
  56:	40 0f 94 c0          	rex sete al
  5a:	40 0f b6 c0          	rex movzx eax,al
  5e:	e9 02 00 00 00       	jmp    65 <main+0x65>
  63:	31 c0                	xor    eax,eax
  65:	48 8b 5d f8          	mov    rbx,QWORD PTR [rbp-0x8]
  69:	c9                   	leave
  6a:	c3                   	ret
