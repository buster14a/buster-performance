
cc.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <target>:
   0:	40 55                	rex push %rbp
   2:	48 89 e5             	mov    %rsp,%rbp
   5:	48 83 ec 00          	sub    $0x0,%rsp
   9:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 10 <target+0x10>
			c: R_X86_64_PC32	addr-0x4
  10:	41 8b 00             	mov    (%r8),%eax
  13:	83 c0 01             	add    $0x1,%eax
  16:	41 89 00             	mov    %eax,(%r8)
  19:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 20 <target+0x20>
			1c: R_X86_64_PC32	c-0x4
  20:	4c 89 c0             	mov    %r8,%rax
  23:	c9                   	leave
  24:	c3                   	ret

0000000000000025 <arg>:
  25:	40 55                	rex push %rbp
  27:	48 89 e5             	mov    %rsp,%rbp
  2a:	48 83 ec 40          	sub    $0x40,%rsp
  2e:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 35 <arg+0x10>
			31: R_X86_64_PC32	value-0x4
  35:	41 8b 00             	mov    (%r8),%eax
  38:	83 c0 01             	add    $0x1,%eax
  3b:	41 89 00             	mov    %eax,(%r8)
  3e:	40 50                	rex push %rax
  40:	40 52                	rex push %rdx
  42:	48 c7 c0 03 00 00 00 	mov    $0x3,%rax
  49:	48 89 45 c0          	mov    %rax,-0x40(%rbp)
  4d:	48 99                	cqto
  4f:	48 89 55 c8          	mov    %rdx,-0x38(%rbp)
  53:	40 5a                	rex pop %rdx
  55:	40 58                	rex pop %rax
  57:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
  5b:	48 8b 55 c8          	mov    -0x38(%rbp),%rdx
  5f:	c9                   	leave
  60:	c3                   	ret

0000000000000061 <f>:
  61:	40 55                	rex push %rbp
  63:	48 89 e5             	mov    %rsp,%rbp
  66:	48 81 ec b0 00 00 00 	sub    $0xb0,%rsp
  6d:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 74 <f+0x13>
			70: R_X86_64_PC32	a-0x4
  74:	40 50                	rex push %rax
  76:	40 52                	rex push %rdx
  78:	48 c7 c0 01 00 00 00 	mov    $0x1,%rax
  7f:	48 89 45 e0          	mov    %rax,-0x20(%rbp)
  83:	48 99                	cqto
  85:	48 89 55 e8          	mov    %rdx,-0x18(%rbp)
  89:	40 5a                	rex pop %rdx
  8b:	40 58                	rex pop %rax
  8d:	4c 89 45 98          	mov    %r8,-0x68(%rbp)
  91:	40 50                	rex push %rax
  93:	48 8b 45 e0          	mov    -0x20(%rbp),%rax
  97:	48 89 85 70 ff ff ff 	mov    %rax,-0x90(%rbp)
  9e:	48 8b 45 e8          	mov    -0x18(%rbp),%rax
  a2:	48 89 85 78 ff ff ff 	mov    %rax,-0x88(%rbp)
  a9:	40 58                	rex pop %rax
  ab:	40 50                	rex push %rax
  ad:	40 51                	rex push %rcx
  af:	40 52                	rex push %rdx
  b1:	40 56                	rex push %rsi
  b3:	40 57                	rex push %rdi
  b5:	41 50                	push   %r8
  b7:	41 51                	push   %r9
  b9:	41 52                	push   %r10
  bb:	41 53                	push   %r11
  bd:	48 83 ec 08          	sub    $0x8,%rsp
  c1:	48 8b b5 70 ff ff ff 	mov    -0x90(%rbp),%rsi
  c8:	48 8b 95 78 ff ff ff 	mov    -0x88(%rbp),%rdx
  cf:	48 8b 7d 98          	mov    -0x68(%rbp),%rdi
  d3:	c7 c1 05 00 00 00    	mov    $0x5,%ecx
  d9:	e8 00 00 00 00       	call   de <f+0x7d>
			da: R_X86_64_PLT32	__atomic_fetch_add_16-0x4
  de:	48 89 45 c0          	mov    %rax,-0x40(%rbp)
  e2:	48 89 55 c8          	mov    %rdx,-0x38(%rbp)
  e6:	40 50                	rex push %rax
  e8:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
  ec:	48 89 45 a0          	mov    %rax,-0x60(%rbp)
  f0:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
  f4:	48 89 45 a8          	mov    %rax,-0x58(%rbp)
  f8:	40 58                	rex pop %rax
  fa:	40 50                	rex push %rax
  fc:	40 51                	rex push %rcx
  fe:	40 52                	rex push %rdx
 100:	40 56                	rex push %rsi
 102:	40 57                	rex push %rdi
 104:	41 53                	push   %r11
 106:	48 8b 75 a0          	mov    -0x60(%rbp),%rsi
 10a:	48 8b 7d a8          	mov    -0x58(%rbp),%rdi
 10e:	48 8b 8d 70 ff ff ff 	mov    -0x90(%rbp),%rcx
 115:	4c 8b 9d 78 ff ff ff 	mov    -0x88(%rbp),%r11
 11c:	48 89 f0             	mov    %rsi,%rax
 11f:	48 89 fa             	mov    %rdi,%rdx
 122:	48 01 c8             	add    %rcx,%rax
 125:	4c 11 da             	adc    %r11,%rdx
 128:	48 89 85 50 ff ff ff 	mov    %rax,-0xb0(%rbp)
 12f:	48 89 95 58 ff ff ff 	mov    %rdx,-0xa8(%rbp)
 136:	41 5b                	pop    %r11
 138:	40 5f                	rex pop %rdi
 13a:	40 5e                	rex pop %rsi
 13c:	40 5a                	rex pop %rdx
 13e:	40 59                	rex pop %rcx
 140:	40 58                	rex pop %rax
 142:	40 50                	rex push %rax
 144:	48 8b 85 50 ff ff ff 	mov    -0xb0(%rbp),%rax
 14b:	48 89 45 a0          	mov    %rax,-0x60(%rbp)
 14f:	48 8b 85 58 ff ff ff 	mov    -0xa8(%rbp),%rax
 156:	48 89 45 a8          	mov    %rax,-0x58(%rbp)
 15a:	40 58                	rex pop %rax
 15c:	48 83 c4 08          	add    $0x8,%rsp
 160:	41 5b                	pop    %r11
 162:	41 5a                	pop    %r10
 164:	41 59                	pop    %r9
 166:	41 58                	pop    %r8
 168:	40 5f                	rex pop %rdi
 16a:	40 5e                	rex pop %rsi
 16c:	40 5a                	rex pop %rdx
 16e:	40 59                	rex pop %rcx
 170:	40 58                	rex pop %rax
 172:	c9                   	leave
 173:	c3                   	ret

0000000000000174 <g>:
 174:	40 55                	rex push %rbp
 176:	48 89 e5             	mov    %rsp,%rbp
 179:	48 81 ec b0 00 00 00 	sub    $0xb0,%rsp
 180:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 187 <g+0x13>
			183: R_X86_64_PC32	b-0x4
 187:	49 c7 c3 01 00 00 00 	mov    $0x1,%r11
 18e:	4c 89 5d e0          	mov    %r11,-0x20(%rbp)
 192:	df ad e0 ff ff ff    	fildll -0x20(%rbp)
 198:	45 31 db             	xor    %r11d,%r11d
 19b:	4c 89 5d e8          	mov    %r11,-0x18(%rbp)
 19f:	db bd e0 ff ff ff    	fstpt  -0x20(%rbp)
 1a5:	4c 89 45 98          	mov    %r8,-0x68(%rbp)
 1a9:	4c 8b 5d e0          	mov    -0x20(%rbp),%r11
 1ad:	4c 89 9d 70 ff ff ff 	mov    %r11,-0x90(%rbp)
 1b4:	4c 8b 5d e8          	mov    -0x18(%rbp),%r11
 1b8:	4c 89 9d 78 ff ff ff 	mov    %r11,-0x88(%rbp)
 1bf:	40 50                	rex push %rax
 1c1:	40 51                	rex push %rcx
 1c3:	40 52                	rex push %rdx
 1c5:	40 56                	rex push %rsi
 1c7:	40 57                	rex push %rdi
 1c9:	41 50                	push   %r8
 1cb:	41 51                	push   %r9
 1cd:	41 52                	push   %r10
 1cf:	41 53                	push   %r11
 1d1:	48 83 ec 08          	sub    $0x8,%rsp
 1d5:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 1d9:	c7 c7 10 00 00 00    	mov    $0x10,%edi
 1df:	48 8d 55 c0          	lea    -0x40(%rbp),%rdx
 1e3:	c7 c1 05 00 00 00    	mov    $0x5,%ecx
 1e9:	e8 00 00 00 00       	call   1ee <g+0x7a>
			1ea: R_X86_64_PLT32	__atomic_load-0x4
 1ee:	4c 8b 5d c0          	mov    -0x40(%rbp),%r11
 1f2:	4c 89 5d a0          	mov    %r11,-0x60(%rbp)
 1f6:	4c 8b 5d c8          	mov    -0x38(%rbp),%r11
 1fa:	4c 89 5d a8          	mov    %r11,-0x58(%rbp)
 1fe:	45 31 db             	xor    %r11d,%r11d
 201:	4c 89 9d 58 ff ff ff 	mov    %r11,-0xa8(%rbp)
 208:	db ad a0 ff ff ff    	fldt   -0x60(%rbp)
 20e:	db ad 70 ff ff ff    	fldt   -0x90(%rbp)
 214:	de c1                	faddp  %st,%st(1)
 216:	db bd 50 ff ff ff    	fstpt  -0xb0(%rbp)
 21c:	4c 8b 9d 50 ff ff ff 	mov    -0xb0(%rbp),%r11
 223:	4c 89 5d a0          	mov    %r11,-0x60(%rbp)
 227:	4c 8b 9d 58 ff ff ff 	mov    -0xa8(%rbp),%r11
 22e:	4c 89 5d a8          	mov    %r11,-0x58(%rbp)
 232:	31 c0                	xor    %eax,%eax
 234:	89 45 aa             	mov    %eax,-0x56(%rbp)
 237:	66 40 89 45 ae       	rex mov %ax,-0x52(%rbp)
 23c:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 240:	c7 c7 10 00 00 00    	mov    $0x10,%edi
 246:	48 8d 55 c0          	lea    -0x40(%rbp),%rdx
 24a:	48 8d 4d a0          	lea    -0x60(%rbp),%rcx
 24e:	41 c7 c0 05 00 00 00 	mov    $0x5,%r8d
 255:	41 c7 c1 05 00 00 00 	mov    $0x5,%r9d
 25c:	e8 00 00 00 00       	call   261 <g+0xed>
			25d: R_X86_64_PLT32	__atomic_compare_exchange-0x4
 261:	0f b6 c0             	movzbl %al,%eax
 264:	85 c0                	test   %eax,%eax
 266:	0f 84 82 ff ff ff    	je     1ee <g+0x7a>
 26c:	48 83 c4 08          	add    $0x8,%rsp
 270:	41 5b                	pop    %r11
 272:	41 5a                	pop    %r10
 274:	41 59                	pop    %r9
 276:	41 58                	pop    %r8
 278:	40 5f                	rex pop %rdi
 27a:	40 5e                	rex pop %rsi
 27c:	40 5a                	rex pop %rdx
 27e:	40 59                	rex pop %rcx
 280:	40 58                	rex pop %rax
 282:	c9                   	leave
 283:	c3                   	ret

0000000000000284 <h>:
 284:	40 55                	rex push %rbp
 286:	48 89 e5             	mov    %rsp,%rbp
 289:	48 81 ec d0 00 00 00 	sub    $0xd0,%rsp
 290:	e8 6b fd ff ff       	call   0 <target>
 295:	49 89 c0             	mov    %rax,%r8
 298:	41 50                	push   %r8
 29a:	48 83 ec 08          	sub    $0x8,%rsp
 29e:	e8 82 fd ff ff       	call   25 <arg>
 2a3:	48 89 45 c0          	mov    %rax,-0x40(%rbp)
 2a7:	48 89 55 c8          	mov    %rdx,-0x38(%rbp)
 2ab:	48 83 c4 08          	add    $0x8,%rsp
 2af:	41 58                	pop    %r8
 2b1:	48 89 4d b0          	mov    %rcx,-0x50(%rbp)
 2b5:	48 89 55 b8          	mov    %rdx,-0x48(%rbp)
 2b9:	4d 89 c3             	mov    %r8,%r11
 2bc:	4c 89 5d a0          	mov    %r11,-0x60(%rbp)
 2c0:	40 50                	rex push %rax
 2c2:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
 2c6:	48 89 85 70 ff ff ff 	mov    %rax,-0x90(%rbp)
 2cd:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
 2d1:	48 89 85 78 ff ff ff 	mov    %rax,-0x88(%rbp)
 2d8:	40 58                	rex pop %rax
 2da:	4c 8b 5d a0          	mov    -0x60(%rbp),%r11
 2de:	49 8b 03             	mov    (%r11),%rax
 2e1:	48 89 45 98          	mov    %rax,-0x68(%rbp)
 2e5:	40 50                	rex push %rax
 2e7:	40 52                	rex push %rdx
 2e9:	48 8b 45 98          	mov    -0x68(%rbp),%rax
 2ed:	48 89 85 50 ff ff ff 	mov    %rax,-0xb0(%rbp)
 2f4:	48 99                	cqto
 2f6:	48 89 95 58 ff ff ff 	mov    %rdx,-0xa8(%rbp)
 2fd:	40 5a                	rex pop %rdx
 2ff:	40 58                	rex pop %rax
 301:	40 50                	rex push %rax
 303:	40 51                	rex push %rcx
 305:	40 52                	rex push %rdx
 307:	40 56                	rex push %rsi
 309:	40 57                	rex push %rdi
 30b:	41 53                	push   %r11
 30d:	48 8b b5 50 ff ff ff 	mov    -0xb0(%rbp),%rsi
 314:	48 8b bd 58 ff ff ff 	mov    -0xa8(%rbp),%rdi
 31b:	48 8b 8d 70 ff ff ff 	mov    -0x90(%rbp),%rcx
 322:	4c 8b 9d 78 ff ff ff 	mov    -0x88(%rbp),%r11
 329:	48 89 f0             	mov    %rsi,%rax
 32c:	48 89 fa             	mov    %rdi,%rdx
 32f:	48 01 c8             	add    %rcx,%rax
 332:	4c 11 da             	adc    %r11,%rdx
 335:	48 89 85 30 ff ff ff 	mov    %rax,-0xd0(%rbp)
 33c:	48 89 95 38 ff ff ff 	mov    %rdx,-0xc8(%rbp)
 343:	41 5b                	pop    %r11
 345:	40 5f                	rex pop %rdi
 347:	40 5e                	rex pop %rsi
 349:	40 5a                	rex pop %rdx
 34b:	40 59                	rex pop %rcx
 34d:	40 58                	rex pop %rax
 34f:	48 8b 8d 30 ff ff ff 	mov    -0xd0(%rbp),%rcx
 356:	48 8b 45 98          	mov    -0x68(%rbp),%rax
 35a:	4c 8b 5d a0          	mov    -0x60(%rbp),%r11
 35e:	f0 49 0f b1 8b 00 00 	lock cmpxchg %rcx,0x0(%r11)
 365:	00 00
 367:	0f 85 6d ff ff ff    	jne    2da <h+0x56>
 36d:	48 89 c8             	mov    %rcx,%rax
 370:	48 8b 4d b0          	mov    -0x50(%rbp),%rcx
 374:	48 8b 55 b8          	mov    -0x48(%rbp),%rdx
 378:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 37f <h+0xfb>
			37b: R_X86_64_PC32	addr-0x4
 37f:	45 8b 00             	mov    (%r8),%r8d
 382:	41 83 f8 01          	cmp    $0x1,%r8d
 386:	0f 85 28 00 00 00    	jne    3b4 <h+0x130>
 38c:	4c 8d 0d 00 00 00 00 	lea    0x0(%rip),%r9        # 393 <h+0x10f>
			38f: R_X86_64_PC32	value-0x4
 393:	45 8b 09             	mov    (%r9),%r9d
 396:	41 83 f9 01          	cmp    $0x1,%r9d
 39a:	41 0f 94 c1          	sete   %r9b
 39e:	45 0f b6 c9          	movzbl %r9b,%r9d
 3a2:	44 89 c8             	mov    %r9d,%eax
 3a5:	85 c0                	test   %eax,%eax
 3a7:	40 0f 95 c0          	rex setne %al
 3ab:	40 0f b6 c0          	rex movzbl %al,%eax
 3af:	e9 02 00 00 00       	jmp    3b6 <h+0x132>
 3b4:	31 c0                	xor    %eax,%eax
 3b6:	c9                   	leave
 3b7:	c3                   	ret
