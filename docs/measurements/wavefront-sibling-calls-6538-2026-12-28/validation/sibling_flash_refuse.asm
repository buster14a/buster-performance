Disassembly of section .text:

0000000000000000 <flash_escape_callee>:
   0:	rex push %rbp
   2:	mov    %rsp,%rbp
   5:	sub    $0x840,%rsp
   c:	lea    -0x800(%rbp),%rax
  13:	mov    $0x0,%ecx
  18:	cmp    $0x100,%ecx
  1e:	jb     33 <flash_escape_callee+0x33>
  20:	mov    (%rsi),%rcx
  23:	xor    -0x800(%rbp),%rcx
  2a:	xor    -0x8(%rbp),%rcx
  2e:	mov    %rcx,%rax
  31:	leave
  32:	ret
  33:	mov    %ecx,%edx
  35:	mov    %ecx,%r8d
  38:	movabs $0x9e3779b97f4a7c15,%r9
  42:	imul   %r9,%r8
  46:	mov    %rdi,%r9
  49:	add    %r8,%r9
  4c:	mov    %r9,(%rax,%rdx,8)
  50:	lea    0x1(%rcx),%ecx
  53:	jmp    18 <flash_escape_callee+0x18>
  55:	int3
  56:	int3
  57:	int3
  58:	int3
  59:	int3
  5a:	int3
  5b:	int3
  5c:	int3
  5d:	int3
  5e:	int3
  5f:	int3

0000000000000060 <flash_escape_caller>:
  60:	rex push %rbp
  62:	mov    %rsp,%rbp
  65:	sub    $0xc0,%rsp
  6c:	lea    -0x80(%rbp),%rax
  70:	mov    $0x0,%ecx
  75:	cmp    $0x10,%ecx
  78:	jb     91 <flash_escape_caller+0x31>
  7a:	lea    -0x40(%rbp),%rcx
  7e:	mov    %rsi,%rdi
  81:	mov    %rcx,%rsi
  84:	call   89 <flash_escape_caller+0x29>
			85: R_X86_64_PLT32	flash_escape_callee-0x4
  89:	mov    %rax,%rcx
  8c:	mov    %rcx,%rax
  8f:	leave
  90:	ret
  91:	mov    %ecx,%edx
  93:	mov    %ecx,%r8d
  96:	movabs $0x100000001b3,%r9
  a0:	imul   %r9,%r8
  a4:	mov    %rdi,%r9
  a7:	add    %r8,%r9
  aa:	mov    %r9,(%rax,%rdx,8)
  ae:	lea    0x1(%rcx),%ecx
  b1:	jmp    75 <flash_escape_caller+0x15>
  b3:	int3
  b4:	int3
  b5:	int3
  b6:	int3
  b7:	int3
  b8:	int3
  b9:	int3
  ba:	int3
  bb:	int3
  bc:	int3
  bd:	int3
  be:	int3
  bf:	int3

00000000000000c0 <flash_escape_global_callee>:
  c0:	rex push %rbp
  c2:	mov    %rsp,%rbp
  c5:	sub    $0x840,%rsp
  cc:	lea    -0x800(%rbp),%rax
  d3:	mov    $0x0,%ecx
  d8:	cmp    $0x100,%ecx
  de:	jb     fa <flash_escape_global_callee+0x3a>
  e0:	mov    0x0(%rip),%rcx        # e7 <flash_escape_global_callee+0x27>
			e3: R_X86_64_PC32	flash_escape_slot-0x4
  e7:	mov    (%rcx),%rdx
  ea:	xor    -0x800(%rbp),%rdx
  f1:	xor    -0x8(%rbp),%rdx
  f5:	mov    %rdx,%rax
  f8:	leave
  f9:	ret
  fa:	mov    %ecx,%edx
  fc:	mov    %ecx,%esi
  fe:	movabs $0xbf58476d1ce4e5b9,%r8
 108:	imul   %r8,%rsi
 10c:	mov    %rdi,%r8
 10f:	xor    %rsi,%r8
 112:	mov    %r8,(%rax,%rdx,8)
 116:	lea    0x1(%rcx),%ecx
 119:	jmp    d8 <flash_escape_global_callee+0x18>
 11b:	int3
 11c:	int3
 11d:	int3
 11e:	int3
 11f:	int3

0000000000000120 <flash_escape_global_caller>:
 120:	rex push %rbp
 122:	mov    %rsp,%rbp
 125:	sub    $0xc0,%rsp
 12c:	lea    -0x80(%rbp),%rax
 130:	mov    $0x0,%ecx
 135:	cmp    $0x10,%ecx
 138:	jb     155 <flash_escape_global_caller+0x35>
 13a:	lea    -0x40(%rbp),%rcx
 13e:	mov    %rcx,0x0(%rip)        # 145 <flash_escape_global_caller+0x25>
			141: R_X86_64_PC32	flash_escape_slot-0x4
 145:	mov    %rsi,%rdi
 148:	call   14d <flash_escape_global_caller+0x2d>
			149: R_X86_64_PLT32	flash_escape_global_callee-0x4
 14d:	mov    %rax,%rcx
 150:	mov    %rcx,%rax
 153:	leave
 154:	ret
 155:	mov    %ecx,%edx
 157:	mov    %ecx,%r8d
 15a:	movabs $0x94d049bb133111eb,%r9
 164:	imul   %r9,%r8
 168:	mov    %rdi,%r9
 16b:	xor    %r8,%r9
 16e:	mov    %r9,(%rax,%rdx,8)
 172:	lea    0x1(%rcx),%ecx
 175:	jmp    135 <flash_escape_global_caller+0x15>
 177:	int3
 178:	int3
 179:	int3
 17a:	int3
 17b:	int3
 17c:	int3
 17d:	int3
 17e:	int3
 17f:	int3

0000000000000180 <flash_conv_i32>:
 180:	rex push %rbp
 182:	mov    %rsp,%rbp
 185:	sub    $0x40,%rsp
 189:	mov    %edi,0x0(%rip)        # 18f <flash_conv_i32+0xf>
			18b: R_X86_64_PC32	flash_conv_trace-0x4
 18f:	mov    %rdi,%rax
 192:	leave
 193:	ret
 194:	int3
 195:	int3
 196:	int3
 197:	int3
 198:	int3
 199:	int3
 19a:	int3
 19b:	int3
 19c:	int3
 19d:	int3
 19e:	int3
 19f:	int3

00000000000001a0 <flash_conv_i32_to_i64>:
 1a0:	rex push %rbp
 1a2:	mov    %rsp,%rbp
 1a5:	sub    $0x40,%rsp
 1a9:	call   1ae <flash_conv_i32_to_i64+0xe>
			1aa: R_X86_64_PLT32	flash_conv_i32-0x4
 1ae:	movslq %eax,%rcx
 1b1:	mov    %rcx,%rax
 1b4:	leave
 1b5:	ret
 1b6:	int3
 1b7:	int3
 1b8:	int3
 1b9:	int3
 1ba:	int3
 1bb:	int3
 1bc:	int3
 1bd:	int3
 1be:	int3
 1bf:	int3

00000000000001c0 <flash_conv_i32_to_u64>:
 1c0:	rex push %rbp
 1c2:	mov    %rsp,%rbp
 1c5:	sub    $0x40,%rsp
 1c9:	call   1ce <flash_conv_i32_to_u64+0xe>
			1ca: R_X86_64_PLT32	flash_conv_i32-0x4
 1ce:	movslq %eax,%rcx
 1d1:	mov    %rcx,%rax
 1d4:	leave
 1d5:	ret
 1d6:	int3
 1d7:	int3
 1d8:	int3
 1d9:	int3
 1da:	int3
 1db:	int3
 1dc:	int3
 1dd:	int3
 1de:	int3
 1df:	int3

00000000000001e0 <main>:
 1e0:	rex push %rbp
 1e2:	mov    %rsp,%rbp
 1e5:	rex push %rbx
 1e7:	push   %r13
 1e9:	push   %r14
 1eb:	push   %r15
 1ed:	sub    $0x50,%rsp
 1f1:	movabs $0x123456789abcdef0,%rdi
 1fb:	movabs $0x55aa55aa55aa55aa,%rsi
 205:	call   20a <main+0x2a>
			206: R_X86_64_PLT32	flash_escape_caller-0x4
 20a:	mov    %rax,%rbx
 20d:	movabs $0xfedcba987654321,%rdi
 217:	movabs $0x13579bdf2468ace0,%rsi
 221:	call   226 <main+0x46>
			222: R_X86_64_PLT32	flash_escape_global_caller-0x4
 226:	mov    %rax,%r13
 229:	mov    $0xffffffff,%edi
 22e:	call   233 <main+0x53>
			22f: R_X86_64_PLT32	flash_conv_i32_to_i64-0x4
 233:	mov    %rax,%r14
 236:	mov    $0x5,%edi
 23b:	call   240 <main+0x60>
			23c: R_X86_64_PLT32	flash_conv_i32_to_i64-0x4
 240:	mov    %rax,%r15
 243:	mov    $0xffffffff,%edi
 248:	call   24d <main+0x6d>
			249: R_X86_64_PLT32	flash_conv_i32_to_u64-0x4
 24d:	mov    %rax,%r9
 250:	lea    0x0(%rip),%rdi        # 257 <main+0x77>
			253: R_X86_64_PC32	.rodata-0x4
 257:	mov    0x0(%rip),%eax        # 25d <main+0x7d>
			259: R_X86_64_PC32	flash_conv_trace-0x4
 25d:	mov    %rax,(%rsp)
 261:	mov    %r14,%rcx
 264:	mov    %r13,%rdx
 267:	mov    %rbx,%rsi
 26a:	mov    %r15,%r8
 26d:	mov    $0x0,%eax
 272:	call   277 <main+0x97>
			273: R_X86_64_PLT32	printf-0x4
 277:	mov    $0x0,%eax
 27c:	mov    -0x8(%rbp),%rbx
 280:	mov    -0x10(%rbp),%r13
 284:	mov    -0x18(%rbp),%r14
 288:	mov    -0x20(%rbp),%r15
 28c:	leave
 28d:	ret
