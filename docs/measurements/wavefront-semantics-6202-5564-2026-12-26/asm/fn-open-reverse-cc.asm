
fn-open-reverse-cc.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <g>:
   0:	40 55                	rex push rbp
   2:	48 89 e5             	mov    rbp,rsp
   5:	48 81 ec 20 01 00 00 	sub    rsp,0x120
   c:	f2 0f 11 85 d8 ff ff ff 	movsd  QWORD PTR [rbp-0x28],xmm0
  14:	49 b9 00 00 00 00 00 00 08 40 	movabs r9,0x4008000000000000
  1e:	48 8b 45 d8          	mov    rax,QWORD PTR [rbp-0x28]
  22:	4d 89 cb             	mov    r11,r9
  25:	66 48 0f 6e c0       	movq   xmm0,rax
  2a:	66 49 0f 6e cb       	movq   xmm1,r11
  2f:	66 0f 2e c1          	ucomisd xmm0,xmm1
  33:	40 0f 94 c0          	rex sete al
  37:	41 0f 9b c3          	setnp  r11b
  3b:	44 20 d8             	and    al,r11b
  3e:	0f b6 c0             	movzx  eax,al
  41:	c9                   	leave
  42:	c3                   	ret

0000000000000043 <main>:
  43:	40 55                	rex push rbp
  45:	48 89 e5             	mov    rbp,rsp
  48:	40 53                	rex push rbx
  4a:	41 55                	push   r13
  4c:	48 81 ec 20 01 00 00 	sub    rsp,0x120
  53:	4c 8d 05 00 00 00 00 	lea    r8,[rip+0x0]        # 5a <main+0x17>	56: R_X86_64_PC32	g-0x4
  5a:	4c 89 c3             	mov    rbx,r8
  5d:	4c 8d 05 00 00 00 00 	lea    r8,[rip+0x0]        # 64 <main+0x21>	60: R_X86_64_PC32	g-0x4
  64:	4d 89 c5             	mov    r13,r8
  67:	31 c0                	xor    eax,eax
  69:	89 45 d0             	mov    DWORD PTR [rbp-0x30],eax
  6c:	44 8b 45 d0          	mov    r8d,DWORD PTR [rbp-0x30]
  70:	45 85 c0             	test   r8d,r8d
  73:	0f 84 08 00 00 00    	je     81 <main+0x3e>
  79:	4d 89 e8             	mov    r8,r13
  7c:	e9 03 00 00 00       	jmp    84 <main+0x41>
  81:	49 89 d8             	mov    r8,rbx
  84:	4c 89 c0             	mov    rax,r8
  87:	48 89 45 c8          	mov    QWORD PTR [rbp-0x38],rax
  8b:	c7 c0 03 00 00 00    	mov    eax,0x3
  91:	48 63 c0             	movsxd rax,eax
  94:	f2 48 0f 2a c0       	cvtsi2sd xmm0,rax
  99:	66 48 0f 7e c0       	movq   rax,xmm0
  9e:	48 89 45 c0          	mov    QWORD PTR [rbp-0x40],rax
  a2:	f2 0f 10 85 c0 ff ff ff 	movsd  xmm0,QWORD PTR [rbp-0x40]
  aa:	c7 c0 01 00 00 00    	mov    eax,0x1
  b0:	4c 8b 5d c8          	mov    r11,QWORD PTR [rbp-0x38]
  b4:	49 ff d3             	rex.WB call r11
  b7:	49 89 c0             	mov    r8,rax
  ba:	44 89 c0             	mov    eax,r8d
  bd:	e9 02 00 00 00       	jmp    c4 <main+0x81>
  c2:	31 c0                	xor    eax,eax
  c4:	48 8b 5d f8          	mov    rbx,QWORD PTR [rbp-0x8]
  c8:	4c 8b 6d f0          	mov    r13,QWORD PTR [rbp-0x10]
  cc:	c9                   	leave
  cd:	c3                   	ret
