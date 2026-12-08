
rf/compiler-rb1p:     file format elf64-x86-64


Disassembly of section .text.buster_start:

Disassembly of section .text.buster_checker:

Disassembly of section .text:

00000000039d5f90 <executable_resolve_others>:
 39d5f90:	push   %rbp
 39d5f91:	push   %r15
 39d5f93:	push   %r14
 39d5f95:	push   %r13
 39d5f97:	push   %r12
 39d5f99:	push   %rbx
 39d5f9a:	sub    $0x98,%rsp
 39d5fa1:	mov    %r9,0x10(%rsp)
 39d5fa6:	mov    %ecx,0x2c(%rsp)
 39d5faa:	test   %r8d,%r8d
 39d5fad:	je     39d655d <executable_resolve_others+0x5cd>
 39d5fb3:	mov    0x78(%rdi),%r14
 39d5fb7:	mov    0x80(%rdi),%rbx
 39d5fbe:	mov    %r8d,%ebp
 39d5fc1:	movzbl 0x12(%rsi),%r8d
 39d5fc6:	mov    0xd0(%rsp),%rax
 39d5fce:	movzbl (%rdx),%ecx
 39d5fd1:	movzbl 0x13(%rsi),%r11d
 39d5fd6:	mov    %rdx,%r10
 39d5fd9:	mov    %rsi,%r9
 39d5fdc:	mov    %rdx,0x40(%rsp)
 39d5fe1:	mov    %rsi,0x38(%rsp)
 39d5fe6:	mov    %rdi,0x30(%rsp)
 39d5feb:	mov    %r14,0x90(%rsp)
 39d5ff3:	mov    %rbx,0x80(%rsp)
 39d5ffb:	mov    0xa0(%rdi),%r14
 39d6002:	mov    0xb8(%rdi),%rbx
 39d6009:	mov    %r8b,0xe(%rsp)
 39d600e:	mov    0x8(%rdx),%r8
 39d6012:	lea    0xc(%rax),%rax
 39d6016:	mov    %cl,0xf(%rsp)
 39d601a:	mov    %r11b,0xd(%rsp)
 39d601f:	mov    %rax,0x60(%rsp)
 39d6024:	mov    %r14,0x50(%rsp)
 39d6029:	mov    %rbx,0x20(%rsp)
 39d602e:	mov    0x20(%rdi),%r14
 39d6032:	mov    0x60(%rdi),%rbx
 39d6036:	mov    %r8,0x68(%rsp)
 39d603b:	mov    %r14,0x88(%rsp)
 39d6043:	mov    %rbx,0x78(%rsp)
 39d6048:	mov    0x340(%rsi),%r14
 39d604f:	mov    0x1e0(%rsi),%rbx
 39d6056:	mov    %r14,0x70(%rsp)
 39d605b:	mov    %rbx,0x48(%rsp)
 39d6060:	jmp    39d608b <executable_resolve_others+0xfb>
 39d6062:	cltq
 39d6064:	add    0x68(%rsp),%rax
 39d6069:	test   %rsi,%rsi
 39d606c:	cmovne %rsi,%rax
 39d6070:	mov    0x70(%rsp),%rdx
 39d6075:	mov    %rax,(%rdx,%rcx,8)
 39d6079:	nopl   0x0(%rax)
 39d6080:	blsr   %ebp,%ebp
 39d6085:	je     39d655d <executable_resolve_others+0x5cd>
 39d608b:	xor    %r14d,%r14d
 39d608e:	tzcnt  %ebp,%r14d
 39d6093:	add    0x2c(%rsp),%r14d
 39d6098:	mov    0x90(%rsp),%rax
 39d60a0:	mov    (%rax,%r14,4),%ecx
 39d60a4:	test   %rcx,%rcx
 39d60a7:	je     39d60d0 <executable_resolve_others+0x140>
 39d60a9:	mov    0x88(%rsp),%rax
 39d60b1:	movzbl (%rax,%rcx,1),%eax
 39d60b5:	add    $0xf7,%al
 39d60b7:	cmp    $0xfe,%al
 39d60b9:	setb   %bl
 39d60bc:	cmpb   $0x0,0xf(%rsp)
 39d60c1:	jne    39d60d9 <executable_resolve_others+0x149>
 39d60c3:	jmp    39d6110 <executable_resolve_others+0x180>
 39d60c5:	data16 cs nopw 0x0(%rax,%rax,1)
 39d60d0:	xor    %ebx,%ebx
 39d60d2:	cmpb   $0x0,0xf(%rsp)
 39d60d7:	je     39d6110 <executable_resolve_others+0x180>
 39d60d9:	mov    0x48(%r9),%rax
 39d60dd:	mov    %r14d,%edx
 39d60e0:	shr    $0x6,%edx
 39d60e3:	mov    (%rax,%rdx,8),%rax
 39d60e7:	bt     %r14,%rax
 39d60eb:	jae    39d6110 <executable_resolve_others+0x180>
 39d60ed:	mov    0x78(%rdi),%rax
 39d60f1:	mov    $0x1,%r15b
 39d60f4:	cmpl   $0x0,(%rax,%r14,4)
 39d60f9:	je     39d612f <executable_resolve_others+0x19f>
 39d60fb:	mov    $0x1,%r11b
 39d60fe:	cmpb   $0x0,0xe(%rsp)
 39d6103:	jne    39d611d <executable_resolve_others+0x18d>
 39d6105:	jmp    39d6150 <executable_resolve_others+0x1c0>
 39d6107:	nopw   0x0(%rax,%rax,1)
 39d6110:	xor    %r15d,%r15d
 39d6113:	xor    %r11d,%r11d
 39d6116:	cmpb   $0x0,0xe(%rsp)
 39d611b:	je     39d6150 <executable_resolve_others+0x1c0>
 39d611d:	mov    0x40(%r9),%rax
 39d6121:	mov    %r14d,%edx
 39d6124:	shr    $0x6,%edx
 39d6127:	shrx   %r14,(%rax,%rdx,8),%r12
 39d612d:	jmp    39d6153 <executable_resolve_others+0x1c3>
 39d612f:	mov    0x98(%rdi),%rax
 39d6136:	cmpb   $0x7,(%rax,%r14,1)
 39d613b:	sete   %r11b
 39d613f:	cmpb   $0x0,0xe(%rsp)
 39d6144:	jne    39d611d <executable_resolve_others+0x18d>
 39d6146:	cs nopw 0x0(%rax,%rax,1)
 39d6150:	xor    %r12d,%r12d
 39d6153:	mov    %r12d,%edx
 39d6156:	mov    $0x0,%r13d
 39d615c:	xor    %eax,%eax
 39d615e:	or     %r11b,%dl
 39d6161:	test   $0x1,%dl
 39d6164:	jne    39d6200 <executable_resolve_others+0x270>
 39d616a:	test   %bl,%bl
 39d616c:	jne    39d621b <executable_resolve_others+0x28b>
 39d6172:	test   $0x1,%r13b
 39d6176:	je     39d6181 <executable_resolve_others+0x1f1>
 39d6178:	mov    0x20(%rsp),%rax
 39d617d:	mov    (%rax,%r14,4),%eax
 39d6181:	mov    %r11d,%ecx
 39d6184:	mov    %ebx,%edx
 39d6186:	xor    $0x1,%cl
 39d6189:	and    %cl,%r15b
 39d618c:	or     %r15b,%dl
 39d618f:	test   $0x1,%dl
 39d6192:	jne    39d6330 <executable_resolve_others+0x3a0>
 39d6198:	cmp    0x18(%r9),%r14d
 39d619c:	je     39d6330 <executable_resolve_others+0x3a0>
 39d61a2:	mov    0x78(%rdi),%rcx
 39d61a6:	mov    (%rcx,%r14,4),%ecx
 39d61aa:	test   %rcx,%rcx
 39d61ad:	je     39d623e <executable_resolve_others+0x2ae>
 39d61b3:	mov    0x20(%rdi),%rax
 39d61b7:	mov    0x60(%rdi),%rdx
 39d61bb:	movzbl (%rax,%rcx,1),%esi
 39d61bf:	mov    (%rdx,%rcx,8),%rcx
 39d61c3:	mov    0x80(%rdi),%rdx
 39d61ca:	mov    (%rdx,%r14,8),%rax
 39d61ce:	add    $0xf9,%sil
 39d61d2:	cmp    $0x1,%sil
 39d61d6:	ja     39d6279 <executable_resolve_others+0x2e9>
 39d61dc:	mov    0x3f0(%r10),%edx
 39d61e3:	add    %ecx,%eax
 39d61e5:	add    0x990(%r10),%edx
 39d61ec:	sub    %edx,%eax
 39d61ee:	test   %bl,%bl
 39d61f0:	je     39d6334 <executable_resolve_others+0x3a4>
 39d61f6:	jmp    39d63b0 <executable_resolve_others+0x420>
 39d61fb:	nopl   0x0(%rax,%rax,1)
 39d6200:	mov    0x98(%r9),%rdx
 39d6207:	mov    %r14d,%esi
 39d620a:	shr    $0x6,%esi
 39d620d:	shrx   %r14,(%rdx,%rsi,8),%r13
 39d6213:	test   %bl,%bl
 39d6215:	je     39d6172 <executable_resolve_others+0x1e2>
 39d621b:	mov    0x80(%rsp),%rax
 39d6223:	mov    0x78(%rsp),%rdx
 39d6228:	mov    (%rax,%r14,8),%eax
 39d622c:	add    (%rdx,%rcx,8),%eax
 39d622f:	test   $0x1,%r13b
 39d6233:	jne    39d6178 <executable_resolve_others+0x1e8>
 39d6239:	jmp    39d6181 <executable_resolve_others+0x1f1>
 39d623e:	mov    0x98(%rdi),%rcx
 39d6245:	movzbl (%rcx,%r14,1),%ecx
 39d624a:	cmp    $0x6,%ecx
 39d624d:	je     39d6288 <executable_resolve_others+0x2f8>
 39d624f:	cmp    $0x7,%ecx
 39d6252:	jne    39d62ce <executable_resolve_others+0x33e>
 39d6254:	mov    0x80(%rdi),%rax
 39d625b:	mov    $0x4,%ecx
 39d6260:	mov    (%rax,%r14,8),%rax
 39d6264:	sub    0x8(%r10),%rax
 39d6268:	movslq %eax,%rdx
 39d626b:	cmp    %rax,%rdx
 39d626e:	jne    39d6322 <executable_resolve_others+0x392>
 39d6274:	jmp    39d6330 <executable_resolve_others+0x3a0>
 39d6279:	add    %ecx,%eax
 39d627b:	test   %bl,%bl
 39d627d:	je     39d6334 <executable_resolve_others+0x3a4>
 39d6283:	jmp    39d63b0 <executable_resolve_others+0x420>
 39d6288:	lea    0x58(%rsp),%rcx
 39d628d:	mov    %r11d,0x1c(%rsp)
 39d6292:	movq   $0x0,0x58(%rsp)
 39d629b:	mov    %r10,%rsi
 39d629e:	mov    %r14d,%edx
 39d62a1:	vzeroupper
 39d62a4:	call   39d5b40 <executable_linker_value>
 39d62a9:	test   %al,%al
 39d62ab:	je     39d6307 <executable_resolve_others+0x377>
 39d62ad:	mov    0x58(%rsp),%eax
 39d62b1:	mov    0x40(%rsp),%r10
 39d62b6:	mov    0x38(%rsp),%r9
 39d62bb:	mov    0x30(%rsp),%rdi
 39d62c0:	mov    0x1c(%rsp),%r11d
 39d62c5:	test   %bl,%bl
 39d62c7:	je     39d6334 <executable_resolve_others+0x3a4>
 39d62c9:	jmp    39d63b0 <executable_resolve_others+0x420>
 39d62ce:	test   %ecx,%ecx
 39d62d0:	jne    39d636b <executable_resolve_others+0x3db>
 39d62d6:	mov    0x90(%rdi),%rdx
 39d62dd:	movzbl (%rdx,%r14,1),%edx
 39d62e2:	mov    %edx,%esi
 39d62e4:	and    $0x30,%sil
 39d62e8:	cmp    $0x20,%sil
 39d62ec:	jne    39d636b <executable_resolve_others+0x3db>
 39d62ee:	and    $0xf,%dl
 39d62f1:	xor    %eax,%eax
 39d62f3:	cmp    $0x6,%dl
 39d62f6:	je     39d6330 <executable_resolve_others+0x3a0>
 39d62f8:	xor    %eax,%eax
 39d62fa:	sub    0x8(%r10),%eax
 39d62fe:	test   %bl,%bl
 39d6300:	je     39d6334 <executable_resolve_others+0x3a4>
 39d6302:	jmp    39d63b0 <executable_resolve_others+0x420>
 39d6307:	mov    0x40(%rsp),%r10
 39d630c:	mov    0x38(%rsp),%r9
 39d6311:	mov    0x30(%rsp),%rdi
 39d6316:	mov    0x1c(%rsp),%r11d
 39d631b:	mov    $0x4,%ecx
 39d6320:	xor    %eax,%eax
 39d6322:	mov    0xd0(%rsp),%rdx
 39d632a:	cmpl   $0x0,(%rdx)
 39d632d:	je     39d6383 <executable_resolve_others+0x3f3>
 39d632f:	nop
 39d6330:	test   %bl,%bl
 39d6332:	jne    39d63b0 <executable_resolve_others+0x420>
 39d6334:	cmpb   $0x0,0x1(%r10)
 39d6339:	jne    39d63b0 <executable_resolve_others+0x420>
 39d633b:	mov    0x98(%rdi),%rcx
 39d6342:	cmpb   $0x7,(%rcx,%r14,1)
 39d6347:	jne    39d63b0 <executable_resolve_others+0x420>
 39d6349:	mov    0x10(%rsp),%rdx
 39d634e:	movslq %eax,%rcx
 39d6351:	cmp    %rcx,(%rdx)
 39d6354:	jle    39d635e <executable_resolve_others+0x3ce>
 39d6356:	mov    0x10(%rsp),%rdx
 39d635b:	mov    %rcx,(%rdx)
 39d635e:	mov    0x10(%rsp),%rdx
 39d6363:	cmp    %rcx,0x8(%rdx)
 39d6367:	jge    39d63b0 <executable_resolve_others+0x420>
 39d6369:	jmp    39d63b9 <executable_resolve_others+0x429>
 39d636b:	cmp    $0x1,%ecx
 39d636e:	mov    $0x4,%ecx
 39d6373:	sbb    $0x0,%ecx
 39d6376:	mov    0xd0(%rsp),%rdx
 39d637e:	cmpl   $0x0,(%rdx)
 39d6381:	jne    39d6330 <executable_resolve_others+0x3a0>
 39d6383:	mov    %ecx,(%rdx)
 39d6385:	movl   $0x0,0x4(%rdx)
 39d638c:	mov    %r14d,0x8(%rdx)
 39d6390:	mov    0x60(%rsp),%rdx
 39d6395:	vxorps %xmm0,%xmm0,%xmm0
 39d6399:	vmovups %ymm0,0x14(%rdx)
 39d639e:	vmovups %ymm0,(%rdx)
 39d63a2:	test   %bl,%bl
 39d63a4:	je     39d6334 <executable_resolve_others+0x3a4>
 39d63a6:	cs nopw 0x0(%rax,%rax,1)
 39d63b0:	mov    0x10(%rsp),%rcx
 39d63b5:	mov    0x8(%rcx),%rcx
 39d63b9:	mov    0x10(%rsp),%rdx
 39d63be:	mov    %rcx,0x8(%rdx)
 39d63c2:	mov    %r12d,%edx
 39d63c5:	and    %r13b,%dl
 39d63c8:	test   $0x1,%dl
 39d63cb:	je     39d6440 <executable_resolve_others+0x4b0>
 39d63cd:	mov    0x4b0(%r10),%esi
 39d63d4:	mov    %eax,%ecx
 39d63d6:	sub    0x3d0(%r10),%rcx
 39d63dd:	mov    0x1ce0(%r10),%edx
 39d63e4:	mov    $0xfffffffa,%r8d
 39d63ea:	sub    %eax,%esi
 39d63ec:	lea    (%rcx,%rdx,8),%edx
 39d63ef:	add    %r8d,%esi
 39d63f2:	mov    0x48(%rsp),%r8
 39d63f7:	and    $0xfffffff8,%edx
 39d63fa:	add    %esi,%edx
 39d63fc:	movw   $0x25ff,(%r8,%rcx,1)
 39d6403:	mov    %edx,0x2(%r8,%rcx,1)
 39d6408:	movw   $0x9066,0x6(%r8,%rcx,1)
 39d6410:	test   %r15b,%r15b
 39d6413:	jne    39d6080 <executable_resolve_others+0xf0>
 39d6419:	mov    0x20(%rsp),%rcx
 39d641e:	mov    %r14d,%edx
 39d6421:	shr    $0x6,%edx
 39d6424:	mov    %eax,(%rcx,%r14,4)
 39d6428:	mov    0x70(%r9),%rcx
 39d642c:	shrx   %r14,(%rcx,%rdx,8),%rdx
 39d6432:	jmp    39d649a <executable_resolve_others+0x50a>
 39d6434:	data16 data16 cs nopw 0x0(%rax,%rax,1)
 39d6440:	test   $0x1,%r13b
 39d6444:	je     39d6486 <executable_resolve_others+0x4f6>
 39d6446:	mov    0x50(%rsp),%rsi
 39d644b:	mov    0x4b0(%r10),%ecx
 39d6452:	mov    $0xfffffffa,%r8d
 39d6458:	mov    %eax,%edx
 39d645a:	sub    0x3d0(%r10),%rdx
 39d6461:	mov    (%rsi,%r14,4),%esi
 39d6465:	sub    %eax,%ecx
 39d6467:	add    %r8d,%ecx
 39d646a:	mov    0x48(%rsp),%r8
 39d646f:	lea    (%rcx,%rsi,8),%ecx
 39d6472:	movw   $0x25ff,(%r8,%rdx,1)
 39d6479:	mov    %ecx,0x2(%r8,%rdx,1)
 39d647e:	movw   $0x9066,0x6(%r8,%rdx,1)
 39d6486:	test   %r15b,%r15b
 39d6489:	jne    39d6080 <executable_resolve_others+0xf0>
 39d648f:	mov    0x20(%rsp),%rcx
 39d6494:	xor    %edx,%edx
 39d6496:	mov    %eax,(%rcx,%r14,4)
 39d649a:	mov    0x50(%rsp),%rcx
 39d649f:	mov    (%rcx,%r14,4),%ecx
 39d64a3:	test   %rcx,%rcx
 39d64a6:	sete   %sil
 39d64aa:	or     %r11b,%sil
 39d64ad:	test   $0x1,%sil
 39d64b1:	jne    39d6080 <executable_resolve_others+0xf0>
 39d64b7:	not    %r13b
 39d64ba:	or     %dl,%r13b
 39d64bd:	and    %r13b,%r12b
 39d64c0:	test   $0x1,%r12b
 39d64c4:	jne    39d6080 <executable_resolve_others+0xf0>
 39d64ca:	test   %bl,%bl
 39d64cc:	je     39d64de <executable_resolve_others+0x54e>
 39d64ce:	xor    %edx,%edx
 39d64d0:	mov    0x348(%r9),%rsi
 39d64d7:	test   %rsi,%rsi
 39d64da:	jne    39d6508 <executable_resolve_others+0x578>
 39d64dc:	jmp    39d6537 <executable_resolve_others+0x5a7>
 39d64de:	mov    0x78(%rdi),%rdx
 39d64e2:	mov    (%rdx,%r14,4),%edx
 39d64e6:	test   %rdx,%rdx
 39d64e9:	je     39d6516 <executable_resolve_others+0x586>
 39d64eb:	mov    0x20(%rdi),%rsi
 39d64ef:	movzbl (%rsi,%rdx,1),%edx
 39d64f3:	add    $0xf9,%dl
 39d64f6:	cmp    $0x2,%dl
 39d64f9:	setb   %dl
 39d64fc:	mov    0x348(%r9),%rsi
 39d6503:	test   %rsi,%rsi
 39d6506:	je     39d6537 <executable_resolve_others+0x5a7>
 39d6508:	mov    (%rsi,%r14,8),%rsi
 39d650c:	test   %dl,%dl
 39d650e:	je     39d6062 <executable_resolve_others+0xd2>
 39d6514:	jmp    39d6541 <executable_resolve_others+0x5b1>
 39d6516:	mov    0x90(%rdi),%rdx
 39d651d:	movzbl (%rdx,%r14,1),%edx
 39d6522:	and    $0xf,%dl
 39d6525:	cmp    $0x6,%dl
 39d6528:	sete   %dl
 39d652b:	mov    0x348(%r9),%rsi
 39d6532:	test   %rsi,%rsi
 39d6535:	jne    39d6508 <executable_resolve_others+0x578>
 39d6537:	xor    %esi,%esi
 39d6539:	test   %dl,%dl
 39d653b:	je     39d6062 <executable_resolve_others+0xd2>
 39d6541:	cmpb   $0x2,0xd(%rsp)
 39d6546:	jne    39d6551 <executable_resolve_others+0x5c1>
 39d6548:	mov    0x990(%r10),%rdx
 39d654f:	jmp    39d6553 <executable_resolve_others+0x5c3>
 39d6551:	xor    %edx,%edx
 39d6553:	cltq
 39d6555:	add    %rdx,%rax
 39d6558:	jmp    39d6070 <executable_resolve_others+0xe0>
 39d655d:	add    $0x98,%rsp
 39d6564:	pop    %rbx
 39d6565:	pop    %r12
 39d6567:	pop    %r13
 39d6569:	pop    %r14
 39d656b:	pop    %r15
 39d656d:	pop    %rbp
 39d656e:	vzeroupper
 39d6571:	ret

Disassembly of section .init:

Disassembly of section .fini:

Disassembly of section .iplt:
