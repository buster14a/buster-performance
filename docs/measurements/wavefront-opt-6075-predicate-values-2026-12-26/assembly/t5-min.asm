
probe/t5-min.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <f1>:
   0:	rex push rbp
   2:	mov    rbp,rsp
   5:	sub    rsp,0x40
   9:	movsd  xmm1,QWORD PTR [rip+0x0]        # 11 <f1+0x11>
  11:	ucomisd xmm0,xmm1
  15:	jne    19 <f1+0x19>
  17:	jnp    20 <f1+0x20>
  19:	call   1e <f1+0x1e>
  1e:	jmp    25 <f1+0x25>
  20:	mov    eax,0x2
  25:	leave
  26:	ret
  27:	int3
  28:	int3
  29:	int3
  2a:	int3
  2b:	int3
  2c:	int3
  2d:	int3
  2e:	int3
  2f:	int3

0000000000000030 <f2>:
  30:	rex push rbp
  32:	mov    rbp,rsp
  35:	sub    rsp,0x40
  39:	cmp    edi,0x5
  3c:	jle    45 <f2+0x15>
  3e:	call   43 <f2+0x13>
  43:	leave
  44:	ret
  45:	mov    eax,0x2
  4a:	leave
  4b:	ret
  4c:	int3
  4d:	int3
  4e:	int3
  4f:	int3

0000000000000050 <f3>:
  50:	rex push rbp
  52:	mov    rbp,rsp
  55:	rex push rbx
  57:	sub    rsp,0x48
  5b:	mov    rbx,rdi
  5e:	call   63 <f3+0x13>
  63:	test   eax,eax
  65:	jne    69 <f3+0x19>
  67:	jmp    5e <f3+0xe>
  69:	mov    rax,rbx
  6c:	mov    rbx,QWORD PTR [rbp-0x8]
  70:	leave
  71:	ret
  72:	int3
  73:	int3
  74:	int3
  75:	int3
  76:	int3
  77:	int3
  78:	int3
  79:	int3
  7a:	int3
  7b:	int3
  7c:	int3
  7d:	int3
  7e:	int3
  7f:	int3

0000000000000080 <f4>:
  80:	rex push rbp
  82:	mov    rbp,rsp
  85:	rex push rbx
  87:	sub    rsp,0x48
  8b:	cmp    edi,0x5
  8e:	setg   al
  91:	movzx  ecx,al
  94:	lea    ebx,[rdi+0x3]
  97:	test   esi,esi
  99:	je     9e <f4+0x1e>
  9b:	lea    esi,[rsi+0x1]
  9e:	test   ecx,ecx
  a0:	je     af <f4+0x2f>
  a2:	call   a7 <f4+0x27>
  a7:	add    eax,ebx
  a9:	mov    rbx,QWORD PTR [rbp-0x8]
  ad:	leave
  ae:	ret
  af:	mov    rax,rsi
  b2:	mov    rbx,QWORD PTR [rbp-0x8]
  b6:	leave
  b7:	ret
  b8:	int3
  b9:	int3
  ba:	int3
  bb:	int3
  bc:	int3
  bd:	int3
  be:	int3
  bf:	int3

00000000000000c0 <f5>:
  c0:	rex push rbp
  c2:	mov    rbp,rsp
  c5:	rex push rbx
  c7:	sub    rsp,0x48
  cb:	cmp    edi,0x5
  ce:	setg   al
  d1:	movzx  ebx,al
  d4:	call   d9 <f5+0x19>
  d9:	add    eax,ebx
  db:	cmp    ebx,0x0
  de:	sete   cl
  e1:	movzx  edx,cl
  e4:	imul   eax,edx
  e7:	mov    rbx,QWORD PTR [rbp-0x8]
  eb:	leave
  ec:	ret
  ed:	int3
  ee:	int3
  ef:	int3

00000000000000f0 <f6>:
  f0:	rex push rbp
  f2:	mov    rbp,rsp
  f5:	rex push rbx
  f7:	sub    rsp,0x48
  fb:	mov    eax,0x5
 100:	xorps  xmm1,xmm1
 103:	cvtsi2sd xmm1,eax
 107:	ucomisd xmm0,xmm1
 10b:	seta   al
 10e:	movzx  ebx,al
 111:	call   116 <f6+0x26>
 116:	add    eax,ebx
 118:	cmp    ebx,0x0
 11b:	sete   cl
 11e:	movzx  edx,cl
 121:	imul   eax,edx
 124:	mov    rbx,QWORD PTR [rbp-0x8]
 128:	leave
 129:	ret
 12a:	int3
 12b:	int3
 12c:	int3
 12d:	int3
 12e:	int3
 12f:	int3

0000000000000130 <f7>:
 130:	rex push rbp
 132:	mov    rbp,rsp
 135:	sub    rsp,0x40
 139:	cmp    edi,esi
 13b:	jl     144 <f7+0x14>
 13d:	call   142 <f7+0x12>
 142:	jmp    149 <f7+0x19>
 144:	mov    eax,0x5
 149:	leave
 14a:	ret
