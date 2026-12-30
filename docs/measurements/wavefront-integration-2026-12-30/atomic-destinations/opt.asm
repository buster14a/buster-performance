
opt.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000000 <f>:
   0:	40 55                	rex push %rbp
   2:	48 89 e5             	mov    %rsp,%rbp
   5:	48 81 ec b0 00 00 00 	sub    $0xb0,%rsp
   c:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 13 <f+0x13>
			f: R_X86_64_PC32	a-0x4
  13:	40 50                	rex push %rax
  15:	40 52                	rex push %rdx
  17:	48 c7 c0 01 00 00 00 	mov    $0x1,%rax
  1e:	48 89 45 e0          	mov    %rax,-0x20(%rbp)
  22:	48 99                	cqto
  24:	48 89 55 e8          	mov    %rdx,-0x18(%rbp)
  28:	40 5a                	rex pop %rdx
  2a:	40 58                	rex pop %rax
  2c:	4c 89 45 98          	mov    %r8,-0x68(%rbp)
  30:	40 50                	rex push %rax
  32:	48 8b 45 e0          	mov    -0x20(%rbp),%rax
  36:	48 89 85 70 ff ff ff 	mov    %rax,-0x90(%rbp)
  3d:	48 8b 45 e8          	mov    -0x18(%rbp),%rax
  41:	48 89 85 78 ff ff ff 	mov    %rax,-0x88(%rbp)
  48:	40 58                	rex pop %rax
  4a:	40 50                	rex push %rax
  4c:	40 51                	rex push %rcx
  4e:	40 52                	rex push %rdx
  50:	40 56                	rex push %rsi
  52:	40 57                	rex push %rdi
  54:	41 50                	push   %r8
  56:	41 51                	push   %r9
  58:	41 52                	push   %r10
  5a:	41 53                	push   %r11
  5c:	48 83 ec 08          	sub    $0x8,%rsp
  60:	48 8b b5 70 ff ff ff 	mov    -0x90(%rbp),%rsi
  67:	48 8b 95 78 ff ff ff 	mov    -0x88(%rbp),%rdx
  6e:	48 8b 7d 98          	mov    -0x68(%rbp),%rdi
  72:	c7 c1 05 00 00 00    	mov    $0x5,%ecx
  78:	e8 00 00 00 00       	call   7d <f+0x7d>
			79: R_X86_64_PLT32	__atomic_fetch_add_16-0x4
  7d:	48 89 45 c0          	mov    %rax,-0x40(%rbp)
  81:	48 89 55 c8          	mov    %rdx,-0x38(%rbp)
  85:	40 50                	rex push %rax
  87:	48 8b 45 c0          	mov    -0x40(%rbp),%rax
  8b:	48 89 45 a0          	mov    %rax,-0x60(%rbp)
  8f:	48 8b 45 c8          	mov    -0x38(%rbp),%rax
  93:	48 89 45 a8          	mov    %rax,-0x58(%rbp)
  97:	40 58                	rex pop %rax
  99:	40 50                	rex push %rax
  9b:	40 51                	rex push %rcx
  9d:	40 52                	rex push %rdx
  9f:	40 56                	rex push %rsi
  a1:	40 57                	rex push %rdi
  a3:	41 53                	push   %r11
  a5:	48 8b 75 a0          	mov    -0x60(%rbp),%rsi
  a9:	48 8b 7d a8          	mov    -0x58(%rbp),%rdi
  ad:	48 8b 8d 70 ff ff ff 	mov    -0x90(%rbp),%rcx
  b4:	4c 8b 9d 78 ff ff ff 	mov    -0x88(%rbp),%r11
  bb:	48 89 f0             	mov    %rsi,%rax
  be:	48 89 fa             	mov    %rdi,%rdx
  c1:	48 01 c8             	add    %rcx,%rax
  c4:	4c 11 da             	adc    %r11,%rdx
  c7:	48 89 85 50 ff ff ff 	mov    %rax,-0xb0(%rbp)
  ce:	48 89 95 58 ff ff ff 	mov    %rdx,-0xa8(%rbp)
  d5:	41 5b                	pop    %r11
  d7:	40 5f                	rex pop %rdi
  d9:	40 5e                	rex pop %rsi
  db:	40 5a                	rex pop %rdx
  dd:	40 59                	rex pop %rcx
  df:	40 58                	rex pop %rax
  e1:	40 50                	rex push %rax
  e3:	48 8b 85 50 ff ff ff 	mov    -0xb0(%rbp),%rax
  ea:	48 89 45 a0          	mov    %rax,-0x60(%rbp)
  ee:	48 8b 85 58 ff ff ff 	mov    -0xa8(%rbp),%rax
  f5:	48 89 45 a8          	mov    %rax,-0x58(%rbp)
  f9:	40 58                	rex pop %rax
  fb:	48 83 c4 08          	add    $0x8,%rsp
  ff:	41 5b                	pop    %r11
 101:	41 5a                	pop    %r10
 103:	41 59                	pop    %r9
 105:	41 58                	pop    %r8
 107:	40 5f                	rex pop %rdi
 109:	40 5e                	rex pop %rsi
 10b:	40 5a                	rex pop %rdx
 10d:	40 59                	rex pop %rcx
 10f:	40 58                	rex pop %rax
 111:	c9                   	leave
 112:	c3                   	ret

0000000000000113 <g>:
 113:	40 55                	rex push %rbp
 115:	48 89 e5             	mov    %rsp,%rbp
 118:	48 81 ec b0 00 00 00 	sub    $0xb0,%rsp
 11f:	4c 8d 05 00 00 00 00 	lea    0x0(%rip),%r8        # 126 <g+0x13>
			122: R_X86_64_PC32	b-0x4
 126:	49 c7 c3 01 00 00 00 	mov    $0x1,%r11
 12d:	4c 89 5d e0          	mov    %r11,-0x20(%rbp)
 131:	df ad e0 ff ff ff    	fildll -0x20(%rbp)
 137:	45 31 db             	xor    %r11d,%r11d
 13a:	4c 89 5d e8          	mov    %r11,-0x18(%rbp)
 13e:	db bd e0 ff ff ff    	fstpt  -0x20(%rbp)
 144:	4c 89 45 98          	mov    %r8,-0x68(%rbp)
 148:	4c 8b 5d e0          	mov    -0x20(%rbp),%r11
 14c:	4c 89 9d 70 ff ff ff 	mov    %r11,-0x90(%rbp)
 153:	4c 8b 5d e8          	mov    -0x18(%rbp),%r11
 157:	4c 89 9d 78 ff ff ff 	mov    %r11,-0x88(%rbp)
 15e:	40 50                	rex push %rax
 160:	40 51                	rex push %rcx
 162:	40 52                	rex push %rdx
 164:	40 56                	rex push %rsi
 166:	40 57                	rex push %rdi
 168:	41 50                	push   %r8
 16a:	41 51                	push   %r9
 16c:	41 52                	push   %r10
 16e:	41 53                	push   %r11
 170:	48 83 ec 08          	sub    $0x8,%rsp
 174:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 178:	c7 c7 10 00 00 00    	mov    $0x10,%edi
 17e:	48 8d 55 c0          	lea    -0x40(%rbp),%rdx
 182:	c7 c1 05 00 00 00    	mov    $0x5,%ecx
 188:	e8 00 00 00 00       	call   18d <g+0x7a>
			189: R_X86_64_PLT32	__atomic_load-0x4
 18d:	4c 8b 5d c0          	mov    -0x40(%rbp),%r11
 191:	4c 89 5d a0          	mov    %r11,-0x60(%rbp)
 195:	4c 8b 5d c8          	mov    -0x38(%rbp),%r11
 199:	4c 89 5d a8          	mov    %r11,-0x58(%rbp)
 19d:	45 31 db             	xor    %r11d,%r11d
 1a0:	4c 89 9d 58 ff ff ff 	mov    %r11,-0xa8(%rbp)
 1a7:	db ad a0 ff ff ff    	fldt   -0x60(%rbp)
 1ad:	db ad 70 ff ff ff    	fldt   -0x90(%rbp)
 1b3:	de c1                	faddp  %st,%st(1)
 1b5:	db bd 50 ff ff ff    	fstpt  -0xb0(%rbp)
 1bb:	4c 8b 9d 50 ff ff ff 	mov    -0xb0(%rbp),%r11
 1c2:	4c 89 5d a0          	mov    %r11,-0x60(%rbp)
 1c6:	4c 8b 9d 58 ff ff ff 	mov    -0xa8(%rbp),%r11
 1cd:	4c 89 5d a8          	mov    %r11,-0x58(%rbp)
 1d1:	31 c0                	xor    %eax,%eax
 1d3:	89 45 aa             	mov    %eax,-0x56(%rbp)
 1d6:	66 40 89 45 ae       	rex mov %ax,-0x52(%rbp)
 1db:	48 8b 75 98          	mov    -0x68(%rbp),%rsi
 1df:	c7 c7 10 00 00 00    	mov    $0x10,%edi
 1e5:	48 8d 55 c0          	lea    -0x40(%rbp),%rdx
 1e9:	48 8d 4d a0          	lea    -0x60(%rbp),%rcx
 1ed:	41 c7 c0 05 00 00 00 	mov    $0x5,%r8d
 1f4:	41 c7 c1 05 00 00 00 	mov    $0x5,%r9d
 1fb:	e8 00 00 00 00       	call   200 <g+0xed>
			1fc: R_X86_64_PLT32	__atomic_compare_exchange-0x4
 200:	0f b6 c0             	movzbl %al,%eax
 203:	85 c0                	test   %eax,%eax
 205:	0f 84 82 ff ff ff    	je     18d <g+0x7a>
 20b:	48 83 c4 08          	add    $0x8,%rsp
 20f:	41 5b                	pop    %r11
 211:	41 5a                	pop    %r10
 213:	41 59                	pop    %r9
 215:	41 58                	pop    %r8
 217:	40 5f                	rex pop %rdi
 219:	40 5e                	rex pop %rsi
 21b:	40 5a                	rex pop %rdx
 21d:	40 59                	rex pop %rcx
 21f:	40 58                	rex pop %rax
 221:	c9                   	leave
 222:	c3                   	ret
 223:	cc                   	int3
 224:	cc                   	int3
 225:	cc                   	int3
 226:	cc                   	int3
 227:	cc                   	int3
 228:	cc                   	int3
 229:	cc                   	int3
 22a:	cc                   	int3
 22b:	cc                   	int3
 22c:	cc                   	int3
 22d:	cc                   	int3
 22e:	cc                   	int3
 22f:	cc                   	int3

0000000000000230 <h>:
 230:	40 55                	rex push %rbp
 232:	48 89 e5             	mov    %rsp,%rbp
 235:	48 83 ec 40          	sub    $0x40,%rsp
 239:	48 8d 05 00 00 00 00 	lea    0x0(%rip),%rax        # 240 <h+0x10>
			23c: R_X86_64_PC32	addr-0x4
 240:	b8 01 00 00 00       	mov    $0x1,%eax
 245:	01 05 00 00 00 00    	add    %eax,0x0(%rip)        # 24b <h+0x1b>
			247: R_X86_64_PC32	addr-0x4
 24b:	48 8d 05 00 00 00 00 	lea    0x0(%rip),%rax        # 252 <h+0x22>
			24e: R_X86_64_PC32	c-0x4
 252:	48 8d 0d 00 00 00 00 	lea    0x0(%rip),%rcx        # 259 <h+0x29>
			255: R_X86_64_PC32	value-0x4
 259:	b9 01 00 00 00       	mov    $0x1,%ecx
 25e:	01 0d 00 00 00 00    	add    %ecx,0x0(%rip)        # 264 <h+0x34>
			260: R_X86_64_PC32	value-0x4
 264:	b9 03 00 00 00       	mov    $0x3,%ecx
 269:	f0 48 01 08          	lock add %rcx,(%rax)
 26d:	8b 05 00 00 00 00    	mov    0x0(%rip),%eax        # 273 <h+0x43>
			26f: R_X86_64_PC32	addr-0x4
 273:	b9 00 00 00 00       	mov    $0x0,%ecx
 278:	83 f8 01             	cmp    $0x1,%eax
 27b:	75 0e                	jne    28b <h+0x5b>
 27d:	8b 05 00 00 00 00    	mov    0x0(%rip),%eax        # 283 <h+0x53>
			27f: R_X86_64_PC32	value-0x4
 283:	83 f8 01             	cmp    $0x1,%eax
 286:	0f 94 c0             	sete   %al
 289:	8b c8                	mov    %eax,%ecx
 28b:	0f b6 c1             	movzbl %cl,%eax
 28e:	c9                   	leave
 28f:	c3                   	ret
