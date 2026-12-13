0000000003c1b240 <foreign_debug_check_mixed_batch>:
 3c1b240:	push   %rbp
 3c1b241:	push   %r15
 3c1b243:	push   %r14
 3c1b245:	push   %r13
 3c1b247:	push   %r12
 3c1b249:	push   %rbx
 3c1b24a:	sub    $0x1f8,%rsp
 3c1b251:	vpandq -0x37bb7e3(%rip){1to8},%zmm1,%zmm3        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b25b:	vpbroadcastq -0x37bb84d(%rip),%zmm4        # 45fa18 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b265:	mov    $0xff,%eax
 3c1b26a:	vpbroadcastq -0x37bb834(%rip),%zmm7        # 45fa40 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b274:	vmovdqa64 %zmm0,%zmm5
 3c1b27a:	vpxor  %xmm0,%xmm0,%xmm0
 3c1b27e:	vmovdqu %ymm0,0x10(%rdi)
 3c1b283:	vmovdqu %ymm0,(%rdi)
 3c1b287:	vpsrlq $0x20,%zmm1,%zmm0
 3c1b28e:	mov    %rdi,%rbx
 3c1b291:	vpxor  %xmm6,%xmm6,%xmm6
 3c1b295:	bzhi   %r8d,%eax,%ebp
 3c1b29a:	kmovd  %ebp,%k3
 3c1b29e:	vptestmq %zmm0,%zmm0,%k5{%k3}
 3c1b2a4:	vpsllvq %zmm3,%zmm4,%zmm8
 3c1b2aa:	kmovd  %k5,%r12d
 3c1b2ae:	vptestmq -0x37bb898(%rip){1to8},%zmm8,%k0{%k3}        # 45fa20 <foreign_debug_test_merge.lane_counts+0x6a0>
 3c1b2b8:	vptestmq -0x37bb89a(%rip){1to8},%zmm8,%k4{%k3}        # 45fa28 <foreign_debug_test_merge.lane_counts+0x6a8>
 3c1b2c2:	vpsllq $0x3f,%zmm8,%zmm1
 3c1b2c9:	kmovd  %k0,%eax
 3c1b2cd:	vpmovq2m %zmm1,%k0
 3c1b2d3:	vpbroadcastq -0x37bb895(%rip),%zmm7{%k4}        # 45fa48 <foreign_debug_test_merge.lane_counts+0x6c8>
 3c1b2dd:	kandb  %k3,%k0,%k1
 3c1b2e1:	kmovd  %k1,%r11d
 3c1b2e5:	vptestmq -0x37bb8bf(%rip){1to8},%zmm8,%k1{%k3}        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6b0>
 3c1b2ef:	mov    %r11d,%r15d
 3c1b2f2:	not    %r15b
 3c1b2f5:	and    %bpl,%r15b
 3c1b2f8:	kmovd  %k1,%r10d
 3c1b2fc:	cmp    %bpl,%al
 3c1b2ff:	jne    3c1b38c <foreign_debug_check_mixed_batch+0x14c>
 3c1b305:	vpbroadcastq 0x10(%rsi),%zmm1
 3c1b30c:	vpsubq %zmm5,%zmm1,%zmm3
 3c1b312:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c1b319:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c1b320:	korb   %k0,%k1,%k0
 3c1b324:	kandb  %k3,%k0,%k0
 3c1b328:	kmovd  %k0,%eax
 3c1b32c:	cmp    %bpl,%al
 3c1b32f:	jne    3c1b38c <foreign_debug_check_mixed_batch+0x14c>
 3c1b331:	mov    (%rsi),%rax
 3c1b334:	mov    0x80(%rax),%eax
 3c1b33a:	vpbroadcastq %rax,%zmm1
 3c1b340:	vpcmpgtq %zmm0,%zmm1,%k0{%k3}
 3c1b346:	kmovd  %k0,%eax
 3c1b34a:	cmp    %bpl,%al
 3c1b34d:	sete   %al
 3c1b350:	jne    3c1b38e <foreign_debug_check_mixed_batch+0x14e>
 3c1b352:	test   %r12b,%r12b
 3c1b355:	je     3c1b38e <foreign_debug_check_mixed_batch+0x14e>
 3c1b357:	cmp    $0xff,%r12b
 3c1b35b:	jne    3c1b594 <foreign_debug_check_mixed_batch+0x354>
 3c1b361:	vpbroadcastq %xmm0,%zmm1
 3c1b367:	vpcmpneqq %zmm1,%zmm0,%k0
 3c1b36e:	kmovd  %k0,%eax
 3c1b372:	test   %al,%al
 3c1b374:	jne    3c1b594 <foreign_debug_check_mixed_batch+0x354>
 3c1b37a:	mov    0xc(%rdx),%eax
 3c1b37d:	mov    0x20(%rsi),%rdi
 3c1b381:	vpbroadcastq (%rdi,%rax,8),%zmm6
 3c1b388:	mov    $0x1,%al
 3c1b38a:	jmp    3c1b38e <foreign_debug_check_mixed_batch+0x14e>
 3c1b38c:	xor    %eax,%eax
 3c1b38e:	mov    %r15d,%edi
 3c1b391:	vpsrlq $0x3d,%zmm6,%zmm9
 3c1b398:	and    %r12b,%dil
 3c1b39b:	kmovd  %edi,%k6
 3c1b39f:	test   %al,%al
 3c1b3a1:	je     3c1b44b <foreign_debug_check_mixed_batch+0x20b>
 3c1b3a7:	vpcmpeqq -0x37bb959(%rip){1to8},%zmm9,%k1{%k6}        # 45fa58 <foreign_debug_test_merge.lane_counts+0x6d8>
 3c1b3b1:	kmovd  %k1,%r14d
 3c1b3b5:	test   %r14b,%r14b
 3c1b3b8:	je     3c1b44b <foreign_debug_check_mixed_batch+0x20b>
 3c1b3be:	vpsrlq $0x20,%zmm6,%zmm0
 3c1b3c5:	vpandq -0x37bb967(%rip){1to8},%zmm0,%zmm0        # 45fa68 <foreign_debug_test_merge.lane_counts+0x6e8>
 3c1b3cf:	vpandq -0x37bb961(%rip){1to8},%zmm6,%zmm4        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b3d9:	movzbl %r14b,%eax
 3c1b3dd:	vptestmq -0x37bb987(%rip){1to8},%zmm6,%k2{%k1}        # 45fa60 <foreign_debug_test_merge.lane_counts+0x6e0>
 3c1b3e7:	mov    0x30(%rsi),%rdi
 3c1b3eb:	tzcnt  %eax,%eax
 3c1b3ef:	vpbroadcastq %rax,%zmm3
 3c1b3f5:	vpermq %zmm0,%zmm3,%zmm3
 3c1b3fb:	vpaddq %zmm2,%zmm4,%zmm1
 3c1b401:	vmovq  %xmm3,%rax
 3c1b406:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c1b40c:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c1b412:	lea    (%rax,%rax,4),%rax
 3c1b416:	shl    $0x4,%rax
 3c1b41a:	vpcmpleuq 0x10(%rdi,%rax,1){1to8},%zmm1,%k0{%k1}
 3c1b423:	kmovd  %k0,%r13d
 3c1b427:	knotb  %k1,%k0
 3c1b42b:	kmovd  %k0,%eax
 3c1b42f:	and    %r14b,%al
 3c1b432:	jne    3c1b768 <foreign_debug_check_mixed_batch+0x528>
 3c1b438:	cmp    %r14b,%r13b
 3c1b43b:	jne    3c1b4cb <foreign_debug_check_mixed_batch+0x28b>
 3c1b441:	and    %r10b,%r14b
 3c1b444:	je     3c1b44f <foreign_debug_check_mixed_batch+0x20f>
 3c1b446:	jmp    3c1b4cb <foreign_debug_check_mixed_batch+0x28b>
 3c1b44b:	test   %al,%al
 3c1b44d:	je     3c1b4cb <foreign_debug_check_mixed_batch+0x28b>
 3c1b44f:	vpcmpeqq -0x37bba41(%rip){1to8},%zmm9,%k1{%k6}        # 45fa18 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b459:	vpcmpeqq -0x37bba23(%rip){1to8},%zmm9,%k0{%k5}        # 45fa40 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b463:	kmovd  %k1,%edi
 3c1b467:	kmovd  %k0,%eax
 3c1b46b:	and    %dil,%r10b
 3c1b46e:	or     %al,%r10b
 3c1b471:	jne    3c1b4cb <foreign_debug_check_mixed_batch+0x28b>
 3c1b473:	vpandq -0x37bba2d(%rip){1to8},%zmm6,%zmm0        # 45fa50 <foreign_debug_test_merge.lane_counts+0x6d0>
 3c1b47d:	vptestmq -0x37bba4f(%rip){1to8},%zmm8,%k2{%k3}        # 45fa38 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b487:	not    %r12b
 3c1b48a:	kmovd  %k4,%eax
 3c1b48e:	kmovd  %r12d,%k3
 3c1b493:	or     %dil,%r12b
 3c1b496:	mov    %eax,%edi
 3c1b498:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c1b49e:	not    %dil
 3c1b4a1:	and    %r15b,%dil
 3c1b4a4:	and    %r12b,%dil
 3c1b4a7:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c1b4ad:	vpaddq -0x37bba47(%rip){1to8},%zmm1,%zmm1{%k2}        # 45fa70 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b4b7:	vpcmpnleuq -0x37bba4a(%rip){1to8},%zmm1,%k0        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b4c2:	kmovd  %k0,%r10d
 3c1b4c6:	test   %dil,%r10b
 3c1b4c9:	je     3c1b511 <foreign_debug_check_mixed_batch+0x2d1>
 3c1b4cb:	mov    %r8d,%eax
 3c1b4ce:	add    %rcx,%rax
 3c1b4d1:	lea    0x40(%rsp),%rdi
 3c1b4d6:	mov    %rcx,%rdx
 3c1b4d9:	mov    %r9,%r8
 3c1b4dc:	mov    %rax,%rcx
 3c1b4df:	vzeroupper
 3c1b4e2:	call   3c1b8f0 <foreign_debug_check>
 3c1b4e7:	vmovdqu 0x50(%rsp),%ymm1
 3c1b4ed:	vmovdqu 0x40(%rsp),%ymm0
 3c1b4f3:	vmovdqu %ymm1,0x10(%rbx)
 3c1b4f8:	vmovdqu %ymm0,(%rbx)
 3c1b4fc:	add    $0x1f8,%rsp
 3c1b503:	pop    %rbx
 3c1b504:	pop    %r12
 3c1b506:	pop    %r13
 3c1b508:	pop    %r14
 3c1b50a:	pop    %r15
 3c1b50c:	pop    %rbp
 3c1b50d:	vzeroupper
 3c1b510:	ret
 3c1b511:	vpaddq %zmm5,%zmm7,%zmm1
 3c1b517:	test   %r11b,%r11b
 3c1b51a:	jne    3c1b745 <foreign_debug_check_mixed_batch+0x505>
 3c1b520:	vmovdqa64 -0x37c5b2a(%rip),%zmm0        # 455a00 <link_test_kinds.counts+0x5720>
 3c1b52a:	dec    %r8d
 3c1b52d:	shr    $1,%bpl
 3c1b530:	mov    (%rdx),%rsi
 3c1b533:	lea    (%r8,%r8,2),%rdi
 3c1b537:	mov    (%rdx,%rdi,8),%rdx
 3c1b53b:	vpermq %zmm5,%zmm0,%zmm0
 3c1b541:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1b548:	kmovd  %k0,%ecx
 3c1b54c:	and    %bpl,%cl
 3c1b54f:	cmpq   $0xffffffffffffffff,(%r9)
 3c1b553:	jne    3c1b558 <foreign_debug_check_mixed_batch+0x318>
 3c1b555:	mov    %rsi,(%r9)
 3c1b558:	movzbl %al,%eax
 3c1b55b:	xor    %edi,%edi
 3c1b55d:	bt     %r8d,%eax
 3c1b561:	mov    0x8(%r9),%r8
 3c1b565:	setb   %dil
 3c1b569:	lea    0x4(%rdx,%rdi,4),%rax
 3c1b56e:	mov    $0xffffffffffffffff,%rdi
 3c1b575:	cmp    %r8,%rsi
 3c1b578:	cmovb  %rdi,%rax
 3c1b57c:	cmp    %cl,%bpl
 3c1b57f:	cmovne %rdi,%rax
 3c1b583:	cmp    $0xffffffffffffffff,%r8
 3c1b587:	cmove  %r8,%rax
 3c1b58b:	mov    %rax,0x8(%r9)
 3c1b58f:	jmp    3c1b4fc <foreign_debug_check_mixed_batch+0x2bc>
 3c1b594:	mov    0x20(%rsi),%rax
 3c1b598:	cmp    $0xff,%r12b
 3c1b59c:	je     3c1b5af <foreign_debug_check_mixed_batch+0x36f>
 3c1b59e:	test   $0x1,%r12b
 3c1b5a2:	jne    3c1b61d <foreign_debug_check_mixed_batch+0x3dd>
 3c1b5a4:	movq   $0x0,0x20(%rsp)
 3c1b5ad:	jmp    3c1b629 <foreign_debug_check_mixed_batch+0x3e9>
 3c1b5af:	mov    $0x410,%di
 3c1b5b3:	vmovdqa -0x37b9efb(%rip),%ymm4        # 4616c0 <foreign_order_sort.masks8+0xfb0>
 3c1b5bb:	vmovdqa -0x37b9f23(%rip),%ymm0        # 4616a0 <foreign_order_sort.masks8+0xf90>
 3c1b5c3:	kmovd  %edi,%k1
 3c1b5c7:	mov    $0x4104,%di
 3c1b5cb:	vmovdqu32 0x8c(%rdx),%zmm1{%k1}{z}
 3c1b5d5:	kmovd  %edi,%k1
 3c1b5d9:	mov    $0x1041,%di
 3c1b5dd:	vmovdqu32 0x4c(%rdx),%zmm6{%k1}{z}
 3c1b5e7:	kmovd  %edi,%k1
 3c1b5eb:	vmovdqu32 0xc(%rdx),%zmm3{%k1}{z}
 3c1b5f5:	kxnorb %k0,%k0,%k1
 3c1b5f9:	vpermi2d %zmm6,%zmm3,%zmm4
 3c1b5ff:	vpxor  %xmm6,%xmm6,%xmm6
 3c1b603:	vpermt2d %zmm1,%zmm0,%zmm4
 3c1b609:	vpmovzxdq %ymm4,%zmm0
 3c1b60f:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c1b616:	mov    $0x1,%al
 3c1b618:	jmp    3c1b38e <foreign_debug_check_mixed_batch+0x14e>
 3c1b61d:	mov    0xc(%rdx),%edi
 3c1b620:	mov    (%rax,%rdi,8),%rdi
 3c1b624:	mov    %rdi,0x20(%rsp)
 3c1b629:	test   $0x2,%r12b
 3c1b62d:	jne    3c1b63a <foreign_debug_check_mixed_batch+0x3fa>
 3c1b62f:	movq   $0x0,0x18(%rsp)
 3c1b638:	jmp    3c1b646 <foreign_debug_check_mixed_batch+0x406>
 3c1b63a:	mov    0x24(%rdx),%edi
 3c1b63d:	mov    (%rax,%rdi,8),%rdi
 3c1b641:	mov    %rdi,0x18(%rsp)
 3c1b646:	test   $0x4,%r12b
 3c1b64a:	jne    3c1b650 <foreign_debug_check_mixed_batch+0x410>
 3c1b64c:	xor    %edi,%edi
 3c1b64e:	jmp    3c1b657 <foreign_debug_check_mixed_batch+0x417>
 3c1b650:	mov    0x3c(%rdx),%edi
 3c1b653:	mov    (%rax,%rdi,8),%rdi
 3c1b657:	test   $0x8,%r12b
 3c1b65b:	jne    3c1b662 <foreign_debug_check_mixed_batch+0x422>
 3c1b65d:	xor    %r14d,%r14d
 3c1b660:	jmp    3c1b672 <foreign_debug_check_mixed_batch+0x432>
 3c1b662:	mov    %rdi,%r14
 3c1b665:	mov    0x54(%rdx),%edi
 3c1b668:	mov    (%rax,%rdi,8),%r13
 3c1b66c:	mov    %r14,%rdi
 3c1b66f:	mov    %r13,%r14
 3c1b672:	mov    %r10d,0x4(%rsp)
 3c1b677:	test   $0x10,%r12b
 3c1b67b:	jne    3c1b688 <foreign_debug_check_mixed_batch+0x448>
 3c1b67d:	movq   $0x0,0x10(%rsp)
 3c1b686:	jmp    3c1b695 <foreign_debug_check_mixed_batch+0x455>
 3c1b688:	mov    0x6c(%rdx),%r10d
 3c1b68c:	mov    (%rax,%r10,8),%r10
 3c1b690:	mov    %r10,0x10(%rsp)
 3c1b695:	test   $0x20,%r12b
 3c1b699:	jne    3c1b6a0 <foreign_debug_check_mixed_batch+0x460>
 3c1b69b:	xor    %r10d,%r10d
 3c1b69e:	jmp    3c1b6ab <foreign_debug_check_mixed_batch+0x46b>
 3c1b6a0:	mov    0x84(%rdx),%r10d
 3c1b6a7:	mov    (%rax,%r10,8),%r10
 3c1b6ab:	test   $0x40,%r12b
 3c1b6af:	jne    3c1b6b6 <foreign_debug_check_mixed_batch+0x476>
 3c1b6b1:	xor    %r13d,%r13d
 3c1b6b4:	jmp    3c1b6c1 <foreign_debug_check_mixed_batch+0x481>
 3c1b6b6:	mov    0x9c(%rdx),%r13d
 3c1b6bd:	mov    (%rax,%r13,8),%r13
 3c1b6c1:	test   %r12b,%r12b
 3c1b6c4:	js     3c1b6ca <foreign_debug_check_mixed_batch+0x48a>
 3c1b6c6:	xor    %eax,%eax
 3c1b6c8:	jmp    3c1b6eb <foreign_debug_check_mixed_batch+0x4ab>
 3c1b6ca:	mov    %r14,0x28(%rsp)
 3c1b6cf:	mov    %rdi,%r14
 3c1b6d2:	mov    %r11d,%edi
 3c1b6d5:	mov    0xb4(%rdx),%r11d
 3c1b6dc:	mov    (%rax,%r11,8),%rax
 3c1b6e0:	mov    %edi,%r11d
 3c1b6e3:	mov    %r14,%rdi
 3c1b6e6:	mov    0x28(%rsp),%r14
 3c1b6eb:	vmovq  0x10(%rsp),%xmm3
 3c1b6f1:	vmovq  %rax,%xmm0
 3c1b6f6:	vmovq  %r13,%xmm1
 3c1b6fb:	vmovq  0x18(%rsp),%xmm4
 3c1b701:	mov    $0x1,%al
 3c1b703:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c1b707:	vmovq  %r10,%xmm1
 3c1b70c:	mov    0x4(%rsp),%r10d
 3c1b711:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c1b715:	vmovq  %rdi,%xmm3
 3c1b71a:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c1b720:	vmovq  %r14,%xmm1
 3c1b725:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c1b729:	vmovq  0x20(%rsp),%xmm3
 3c1b72f:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c1b733:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c1b739:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c1b740:	jmp    3c1b38e <foreign_debug_check_mixed_batch+0x14e>
 3c1b745:	movzbl %r15b,%esi
 3c1b749:	mov    %r9,%rdi
 3c1b74c:	vmovdqa64 %zmm5,%zmm0
 3c1b752:	add    $0x1f8,%rsp
 3c1b759:	pop    %rbx
 3c1b75a:	pop    %r12
 3c1b75c:	pop    %r13
 3c1b75e:	pop    %r14
 3c1b760:	pop    %r15
 3c1b762:	pop    %rbp
 3c1b763:	jmp    3c1bd45 <foreign_debug_checked_fields>
 3c1b768:	movzbl %al,%eax
 3c1b76b:	mov    %rsi,0x20(%rsp)
 3c1b770:	mov    %rsi,%rdi
 3c1b773:	mov    %r9,0x18(%rsp)
 3c1b778:	mov    %r8,0x28(%rsp)
 3c1b77d:	mov    %rdx,0x10(%rsp)
 3c1b782:	mov    %rcx,0x38(%rsp)
 3c1b787:	vmovdqu64 %zmm5,0x1b0(%rsp)
 3c1b792:	vmovdqu64 %zmm2,0x170(%rsp)
 3c1b79d:	mov    %r11d,0x34(%rsp)
 3c1b7a2:	vmovdqu64 %zmm7,0x130(%rsp)
 3c1b7ad:	vmovdqu64 %zmm8,0xf0(%rsp)
 3c1b7b8:	kmovw  %k3,0xe(%rsp)
 3c1b7be:	kmovw  %k4,0xc(%rsp)
 3c1b7c4:	mov    %r10d,0x4(%rsp)
 3c1b7c9:	kmovw  %k5,0xa(%rsp)
 3c1b7cf:	vmovdqu64 %zmm6,0xb0(%rsp)
 3c1b7da:	vmovdqu64 %zmm9,0x70(%rsp)
 3c1b7e5:	kmovw  %k6,0x8(%rsp)
 3c1b7eb:	mov    %eax,%esi
 3c1b7ed:	call   3c1b883 <foreign_debug_strings_further>
 3c1b7f2:	vmovdqu64 0x70(%rsp),%zmm9
 3c1b7fd:	vmovdqu64 0xb0(%rsp),%zmm6
 3c1b808:	vmovdqu64 0xf0(%rsp),%zmm8
 3c1b813:	vmovdqu64 0x130(%rsp),%zmm7
 3c1b81e:	vmovdqu64 0x170(%rsp),%zmm2
 3c1b829:	vmovdqu64 0x1b0(%rsp),%zmm5
 3c1b834:	kmovw  0x8(%rsp),%k6
 3c1b83a:	kmovw  0xa(%rsp),%k5
 3c1b840:	mov    0x4(%rsp),%r10d
 3c1b845:	kmovw  0xc(%rsp),%k4
 3c1b84b:	kmovw  0xe(%rsp),%k3
 3c1b851:	mov    0x34(%rsp),%r11d
 3c1b856:	mov    0x20(%rsp),%rsi
 3c1b85b:	mov    0x38(%rsp),%rcx
 3c1b860:	mov    0x10(%rsp),%rdx
 3c1b865:	mov    0x28(%rsp),%r8
 3c1b86a:	mov    0x18(%rsp),%r9
 3c1b86f:	or     %r13b,%al
 3c1b872:	mov    %eax,%r13d
 3c1b875:	cmp    %r14b,%r13b
 3c1b878:	je     3c1b441 <foreign_debug_check_mixed_batch+0x201>
 3c1b87e:	jmp    3c1b4cb <foreign_debug_check_mixed_batch+0x28b>
