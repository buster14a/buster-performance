
probe/b64-min.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <f1>:
   0:	rex push rbp
   2:	mov    rbp,rsp
   5:	sub    rsp,0x40
   9:	movsd  xmm1,QWORD PTR [rip+0x0]        # 11 <f1+0x11>
  11:	ucomisd xmm0,xmm1
  15:	setnp  al
  18:	je     1f <f1+0x1f>
  1a:	mov    eax,0x0
  1f:	xor    eax,0x1
  22:	test   al,al
  24:	je     2d <f1+0x2d>
  26:	call   2b <f1+0x2b>
  2b:	jmp    32 <f1+0x32>
  2d:	mov    eax,0x2
  32:	leave
  33:	ret
  34:	int3
  35:	int3
  36:	int3
  37:	int3
  38:	int3
  39:	int3
  3a:	int3
  3b:	int3
  3c:	int3
  3d:	int3
  3e:	int3
  3f:	int3

0000000000000040 <f2>:
  40:	rex push rbp
  42:	mov    rbp,rsp
  45:	sub    rsp,0x40
  49:	cmp    edi,0x5
  4c:	setg   al
  4f:	movzx  ecx,al
  52:	test   ecx,ecx
  54:	je     5d <f2+0x1d>
  56:	call   5b <f2+0x1b>
  5b:	leave
  5c:	ret
  5d:	mov    eax,0x2
  62:	leave
  63:	ret
  64:	int3
  65:	int3
  66:	int3
  67:	int3
  68:	int3
  69:	int3
  6a:	int3
  6b:	int3
  6c:	int3
  6d:	int3
  6e:	int3
  6f:	int3

0000000000000070 <f3>:
  70:	rex push rbp
  72:	mov    rbp,rsp
  75:	rex push rbx
  77:	sub    rsp,0x48
  7b:	mov    rbx,rdi
  7e:	call   83 <f3+0x13>
  83:	test   eax,eax
  85:	jne    89 <f3+0x19>
  87:	jmp    7e <f3+0xe>
  89:	mov    rax,rbx
  8c:	mov    rbx,QWORD PTR [rbp-0x8]
  90:	leave
  91:	ret
  92:	int3
  93:	int3
  94:	int3
  95:	int3
  96:	int3
  97:	int3
  98:	int3
  99:	int3
  9a:	int3
  9b:	int3
  9c:	int3
  9d:	int3
  9e:	int3
  9f:	int3

00000000000000a0 <f4>:
  a0:	rex push rbp
  a2:	mov    rbp,rsp
  a5:	rex push rbx
  a7:	sub    rsp,0x48
  ab:	cmp    edi,0x5
  ae:	setg   al
  b1:	movzx  ecx,al
  b4:	lea    ebx,[rdi+0x3]
  b7:	test   esi,esi
  b9:	je     be <f4+0x1e>
  bb:	lea    esi,[rsi+0x1]
  be:	test   ecx,ecx
  c0:	je     cf <f4+0x2f>
  c2:	call   c7 <f4+0x27>
  c7:	add    eax,ebx
  c9:	mov    rbx,QWORD PTR [rbp-0x8]
  cd:	leave
  ce:	ret
  cf:	mov    rax,rsi
  d2:	mov    rbx,QWORD PTR [rbp-0x8]
  d6:	leave
  d7:	ret
  d8:	int3
  d9:	int3
  da:	int3
  db:	int3
  dc:	int3
  dd:	int3
  de:	int3
  df:	int3

00000000000000e0 <f5>:
  e0:	rex push rbp
  e2:	mov    rbp,rsp
  e5:	rex push rbx
  e7:	sub    rsp,0x48
  eb:	cmp    edi,0x5
  ee:	setg   al
  f1:	movzx  ebx,al
  f4:	call   f9 <f5+0x19>
  f9:	add    eax,ebx
  fb:	cmp    ebx,0x0
  fe:	sete   cl
 101:	movzx  edx,cl
 104:	imul   eax,edx
 107:	mov    rbx,QWORD PTR [rbp-0x8]
 10b:	leave
 10c:	ret
 10d:	int3
 10e:	int3
 10f:	int3

0000000000000110 <f6>:
 110:	rex push rbp
 112:	mov    rbp,rsp
 115:	rex push rbx
 117:	sub    rsp,0x48
 11b:	mov    eax,0x5
 120:	xorps  xmm1,xmm1
 123:	cvtsi2sd xmm1,eax
 127:	ucomisd xmm0,xmm1
 12b:	seta   al
 12e:	movzx  ebx,al
 131:	call   136 <f6+0x26>
 136:	add    eax,ebx
 138:	cmp    ebx,0x0
 13b:	sete   cl
 13e:	movzx  edx,cl
 141:	imul   eax,edx
 144:	mov    rbx,QWORD PTR [rbp-0x8]
 148:	leave
 149:	ret
 14a:	int3
 14b:	int3
 14c:	int3
 14d:	int3
 14e:	int3
 14f:	int3

0000000000000150 <f7>:
 150:	rex push rbp
 152:	mov    rbp,rsp
 155:	sub    rsp,0x40
 159:	cmp    edi,esi
 15b:	setl   al
 15e:	xor    eax,0x1
 161:	test   al,al
 163:	je     16c <f7+0x1c>
 165:	call   16a <f7+0x1a>
 16a:	jmp    171 <f7+0x21>
 16c:	mov    eax,0x5
 171:	leave
 172:	ret
