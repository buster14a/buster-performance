0000000003c1b240 <foreign_debug_check_mixed_batch>:
 3c1b240:	push   %rbp
 3c1b241:	push   %r15
 3c1b243:	push   %r14
 3c1b245:	push   %r13
 3c1b247:	push   %r12
 3c1b249:	push   %rbx
 3c1b24a:	sub    $0x58,%rsp
 3c1b24e:	vpandq -0x37bb828(%rip){1to8},%zmm1,%zmm5        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b258:	mov    $0xff,%eax
 3c1b25d:	mov    %rdx,%r10
 3c1b260:	vpsrlq $0x20,%zmm1,%zmm4
 3c1b267:	mov    %rsi,%rdx
 3c1b26a:	vpbroadcastq -0x37bb87c(%rip),%zmm1        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b274:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b278:	vmovdqu %ymm3,0x10(%rdi)
 3c1b27d:	vmovdqu %ymm3,(%rdi)
 3c1b281:	mov    %rdi,%rbx
 3c1b284:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b288:	vpcmpeqq -0x37bb8ba(%rip){1to8},%zmm5,%k2        # 45f9d8 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b292:	vpcmpeqq -0x37bb8b4(%rip){1to8},%zmm5,%k4        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x6a8>
 3c1b29c:	bzhi   %r8d,%eax,%esi
 3c1b2a1:	vpcmpeqq -0x37bb8cb(%rip){1to8},%zmm5,%k6        # 45f9e0 <foreign_debug_test_merge.lane_counts+0x6a0>
 3c1b2ab:	kmovd  %esi,%k1
 3c1b2af:	vptestmq %zmm4,%zmm4,%k3{%k1}
 3c1b2b5:	vptestnmq %zmm5,%zmm5,%k5
 3c1b2bb:	kmovd  %k3,%r11d
 3c1b2bf:	kandb  %k1,%k5,%k0
 3c1b2c3:	korb   %k4,%k2,%k7
 3c1b2c7:	kmovd  %k0,%r12d
 3c1b2cb:	vpcmpeqq -0x37bb8e5(%rip){1to8},%zmm5,%k0        # 45f9f0 <foreign_debug_test_merge.lane_counts+0x6b0>
 3c1b2d5:	kandb  %k1,%k7,%k2
 3c1b2d9:	vpbroadcastq -0x37bb8e3(%rip),%zmm1{%k2}        # 45fa00 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b2e3:	mov    %r12d,%eax
 3c1b2e6:	not    %al
 3c1b2e8:	and    %sil,%al
 3c1b2eb:	korb   %k6,%k0,%k6
 3c1b2ef:	korb   %k7,%k6,%k6
 3c1b2f3:	korb   %k6,%k5,%k6
 3c1b2f7:	kandb  %k1,%k6,%k6
 3c1b2fb:	kmovd  %k6,%ebp
 3c1b2ff:	cmp    %sil,%bpl
 3c1b302:	jne    3c1b394 <foreign_debug_check_mixed_batch+0x154>
 3c1b308:	vpbroadcastq 0x10(%rdx),%zmm5
 3c1b30f:	vpsubq %zmm0,%zmm5,%zmm6
 3c1b315:	vpcmpnltuq %zmm0,%zmm5,%k6
 3c1b31c:	vpcmpleuq %zmm6,%zmm1,%k6{%k6}
 3c1b323:	korb   %k6,%k5,%k5
 3c1b327:	kandb  %k1,%k5,%k5
 3c1b32b:	kmovd  %k5,%ebp
 3c1b32f:	cmp    %sil,%bpl
 3c1b332:	jne    3c1b394 <foreign_debug_check_mixed_batch+0x154>
 3c1b334:	mov    (%rdx),%r14
 3c1b337:	mov    0x80(%r14),%r14d
 3c1b33e:	vpbroadcastq %r14,%zmm5
 3c1b344:	vpcmpgtq %zmm4,%zmm5,%k5{%k1}
 3c1b34a:	kmovd  %k5,%ebp
 3c1b34e:	cmp    %sil,%bpl
 3c1b351:	sete   %r14b
 3c1b355:	jne    3c1b397 <foreign_debug_check_mixed_batch+0x157>
 3c1b357:	test   %r11b,%r11b
 3c1b35a:	je     3c1b397 <foreign_debug_check_mixed_batch+0x157>
 3c1b35c:	cmp    $0xff,%r11b
 3c1b360:	jne    3c1b635 <foreign_debug_check_mixed_batch+0x3f5>
 3c1b366:	vpbroadcastq %xmm4,%zmm3
 3c1b36c:	vpcmpneqq %zmm3,%zmm4,%k5
 3c1b373:	kmovd  %k5,%ebp
 3c1b377:	test   %bpl,%bpl
 3c1b37a:	jne    3c1b635 <foreign_debug_check_mixed_batch+0x3f5>
 3c1b380:	mov    0xc(%r10),%r14d
 3c1b384:	mov    0x20(%rdx),%r15
 3c1b388:	vpbroadcastq (%r15,%r14,8),%zmm3
 3c1b38f:	mov    $0x1,%r14b
 3c1b392:	jmp    3c1b397 <foreign_debug_check_mixed_batch+0x157>
 3c1b394:	xor    %r14d,%r14d
 3c1b397:	mov    %eax,%r15d
 3c1b39a:	korb   %k0,%k4,%k4
 3c1b39e:	vpsrlq $0x3d,%zmm3,%zmm4
 3c1b3a5:	mov    %r10,0x20(%rsp)
 3c1b3aa:	kandb  %k1,%k4,%k4
 3c1b3ae:	and    %r11b,%r15b
 3c1b3b1:	kmovd  %k4,%ebp
 3c1b3b5:	kmovd  %r15d,%k4
 3c1b3ba:	test   %r14b,%r14b
 3c1b3bd:	je     3c1b4c1 <foreign_debug_check_mixed_batch+0x281>
 3c1b3c3:	vpcmpeqq -0x37bb9bd(%rip){1to8},%zmm4,%k5{%k4}        # 45fa10 <foreign_debug_test_merge.lane_counts+0x6d0>
 3c1b3cd:	kmovd  %k5,%r15d
 3c1b3d1:	test   %r15b,%r15b
 3c1b3d4:	je     3c1b4c1 <foreign_debug_check_mixed_batch+0x281>
 3c1b3da:	vpsrlq $0x20,%zmm3,%zmm5
 3c1b3e1:	vpandq -0x37bb9cb(%rip){1to8},%zmm5,%zmm5        # 45fa20 <foreign_debug_test_merge.lane_counts+0x6e0>
 3c1b3eb:	vpandq -0x37bb9c5(%rip){1to8},%zmm3,%zmm7        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b3f5:	kmovb  %k5,%r14d
 3c1b3f9:	vptestmq -0x37bb9eb(%rip){1to8},%zmm3,%k6{%k5}        # 45fa18 <foreign_debug_test_merge.lane_counts+0x6d8>
 3c1b403:	mov    %r12d,%edi
 3c1b406:	xor    %r15d,%r15d
 3c1b409:	tzcnt  %r14d,%r15d
 3c1b40e:	vpbroadcastq %r15,%zmm8
 3c1b414:	mov    0x30(%rdx),%r15
 3c1b418:	vpermq %zmm5,%zmm8,%zmm8
 3c1b41e:	vpaddq %zmm2,%zmm7,%zmm6
 3c1b424:	vmovq  %xmm8,%r12
 3c1b429:	vmovdqa64 %zmm7,%zmm6{%k6}
 3c1b42f:	vpcmpeqq %zmm8,%zmm5,%k5{%k5}
 3c1b435:	lea    (%r12,%r12,4),%r12
 3c1b439:	shl    $0x4,%r12
 3c1b43d:	vpcmpleuq 0x10(%r15,%r12,1){1to8},%zmm6,%k6{%k5}
 3c1b446:	knotb  %k5,%k5
 3c1b44a:	kmovd  %k5,%r13d
 3c1b44e:	and    %r14b,%r13b
 3c1b451:	kmovb  %k6,%r12d
 3c1b455:	je     3c1b4ae <foreign_debug_check_mixed_batch+0x26e>
 3c1b457:	nopw   0x0(%rax,%rax,1)
 3c1b460:	movzbl %r13b,%r10d
 3c1b464:	xor    %r13d,%r13d
 3c1b467:	tzcnt  %r10d,%r13d
 3c1b46c:	kmovd  %r10d,%k5
 3c1b471:	vpbroadcastq %r13,%zmm7
 3c1b477:	vpermq %zmm5,%zmm7,%zmm7
 3c1b47d:	vmovq  %xmm7,%r13
 3c1b482:	vpcmpeqq %zmm7,%zmm5,%k5{%k5}
 3c1b488:	lea    0x0(%r13,%r13,4),%r13
 3c1b48d:	shl    $0x4,%r13
 3c1b491:	vpcmpleuq 0x10(%r15,%r13,1){1to8},%zmm6,%k6{%k5}
 3c1b49a:	knotb  %k5,%k5
 3c1b49e:	kmovb  %k6,%r13d
 3c1b4a2:	or     %r13d,%r12d
 3c1b4a5:	kmovd  %k5,%r13d
 3c1b4a9:	and    %r10b,%r13b
 3c1b4ac:	jne    3c1b460 <foreign_debug_check_mixed_batch+0x220>
 3c1b4ae:	cmp    %r14d,%r12d
 3c1b4b1:	jne    3c1b53d <foreign_debug_check_mixed_batch+0x2fd>
 3c1b4b7:	and    %bpl,%r14b
 3c1b4ba:	mov    %edi,%r12d
 3c1b4bd:	je     3c1b4c6 <foreign_debug_check_mixed_batch+0x286>
 3c1b4bf:	jmp    3c1b53d <foreign_debug_check_mixed_batch+0x2fd>
 3c1b4c1:	test   %r14b,%r14b
 3c1b4c4:	je     3c1b53d <foreign_debug_check_mixed_batch+0x2fd>
 3c1b4c6:	vpcmpeqq -0x37bbaf8(%rip){1to8},%zmm4,%k4{%k4}        # 45f9d8 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b4d0:	vpcmpeqq -0x37bbae2(%rip){1to8},%zmm4,%k3{%k3}        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b4da:	kmovd  %k4,%r14d
 3c1b4de:	kmovd  %k3,%r10d
 3c1b4e2:	and    %r14b,%bpl
 3c1b4e5:	or     %r10b,%bpl
 3c1b4e8:	jne    3c1b53d <foreign_debug_check_mixed_batch+0x2fd>
 3c1b4ea:	vpandq -0x37bbaec(%rip){1to8},%zmm3,%zmm3        # 45fa08 <foreign_debug_test_merge.lane_counts+0x6c8>
 3c1b4f4:	not    %r11b
 3c1b4f7:	kmovd  %k2,%ebp
 3c1b4fb:	kandb  %k1,%k0,%k1
 3c1b4ff:	kmovd  %r11d,%k2
 3c1b504:	mov    %ebp,%r10d
 3c1b507:	or     %r14b,%r11b
 3c1b50a:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c1b510:	not    %r10b
 3c1b513:	and    %r11b,%r10b
 3c1b516:	and    %al,%r10b
 3c1b519:	vpaddq %zmm2,%zmm3,%zmm4{%k4}
 3c1b51f:	vpaddq -0x37bbb01(%rip){1to8},%zmm4,%zmm4{%k1}        # 45fa28 <foreign_debug_test_merge.lane_counts+0x6e8>
 3c1b529:	vpcmpnleuq -0x37bbb04(%rip){1to8},%zmm4,%k0        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b534:	kmovd  %k0,%r11d
 3c1b538:	test   %r10b,%r11b
 3c1b53b:	je     3c1b583 <foreign_debug_check_mixed_batch+0x343>
 3c1b53d:	mov    %r8d,%eax
 3c1b540:	add    %rcx,%rax
 3c1b543:	lea    0x28(%rsp),%rdi
 3c1b548:	mov    %rdx,%rsi
 3c1b54b:	mov    %rcx,%rdx
 3c1b54e:	mov    %r9,%r8
 3c1b551:	mov    %rax,%rcx
 3c1b554:	vzeroupper
 3c1b557:	call   3c1b860 <foreign_debug_check>
 3c1b55c:	vmovdqu 0x38(%rsp),%ymm1
 3c1b562:	vmovdqu 0x28(%rsp),%ymm0
 3c1b568:	vmovdqu %ymm1,0x10(%rbx)
 3c1b56d:	vmovdqu %ymm0,(%rbx)
 3c1b571:	add    $0x58,%rsp
 3c1b575:	pop    %rbx
 3c1b576:	pop    %r12
 3c1b578:	pop    %r13
 3c1b57a:	pop    %r14
 3c1b57c:	pop    %r15
 3c1b57e:	pop    %rbp
 3c1b57f:	vzeroupper
 3c1b582:	ret
 3c1b583:	vmovdqa64 -0x37c5b8d(%rip),%zmm2        # 455a00 <link_test_kinds.counts+0x5720>
 3c1b58d:	vpaddq %zmm0,%zmm1,%zmm1
 3c1b593:	test   %r12b,%r12b
 3c1b596:	je     3c1b654 <foreign_debug_check_mixed_batch+0x414>
 3c1b59c:	kmovd  %eax,%k1
 3c1b5a0:	mov    0x8(%r9),%rcx
 3c1b5a4:	mov    $0xffffffffffffffff,%rsi
 3c1b5ab:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b5af:	vpcompressq %zmm0,%zmm3{%k1}{z}
 3c1b5b5:	vmovq  %xmm3,%rdx
 3c1b5ba:	cmp    $0xffffffffffffffff,%rcx
 3c1b5be:	je     3c1b60f <foreign_debug_check_mixed_batch+0x3cf>
 3c1b5c0:	vpcompressq %zmm1,%zmm0{%k1}{z}
 3c1b5c6:	movzbl %al,%edi
 3c1b5c9:	vpermq %zmm3,%zmm2,%zmm1
 3c1b5cf:	mov    $0xff,%r10d
 3c1b5d5:	popcnt %edi,%edi
 3c1b5d9:	movzbl %dil,%r8d
 3c1b5dd:	bzhi   %r8d,%r10d,%r8d
 3c1b5e2:	shr    $1,%r8d
 3c1b5e5:	vpcmpnleuq %zmm1,%zmm0,%k0
 3c1b5ec:	kmovd  %k0,%r10d
 3c1b5f0:	test   %r8b,%r10b
 3c1b5f3:	jne    3c1b60f <foreign_debug_check_mixed_batch+0x3cf>
 3c1b5f5:	dec    %rdi
 3c1b5f8:	cmp    %rcx,%rdx
 3c1b5fb:	vmovq  %rdi,%xmm1
 3c1b600:	vpermq %zmm0,%zmm1,%zmm0
 3c1b606:	vmovq  %xmm0,%rdi
 3c1b60b:	cmovae %rdi,%rsi
 3c1b60f:	mov    (%r9),%rdi
 3c1b612:	test   %al,%al
 3c1b614:	cmovne %rsi,%rcx
 3c1b618:	cmove  %rdi,%rdx
 3c1b61c:	cmp    $0xffffffffffffffff,%rdi
 3c1b620:	cmovne %rdi,%rdx
 3c1b624:	mov    %rdx,(%r9)
 3c1b627:	mov    %rcx,0x8(%r9)
 3c1b62b:	movb   $0x1,0x10(%r9)
 3c1b630:	jmp    3c1b571 <foreign_debug_check_mixed_batch+0x331>
 3c1b635:	mov    0x20(%rdx),%r14
 3c1b639:	cmp    $0xff,%r11b
 3c1b63d:	je     3c1b6c5 <foreign_debug_check_mixed_batch+0x485>
 3c1b643:	test   $0x1,%r11b
 3c1b647:	jne    3c1b734 <foreign_debug_check_mixed_batch+0x4f4>
 3c1b64d:	xor    %ebp,%ebp
 3c1b64f:	jmp    3c1b73c <foreign_debug_check_mixed_batch+0x4fc>
 3c1b654:	mov    0x20(%rsp),%rcx
 3c1b659:	vpermq %zmm0,%zmm2,%zmm0
 3c1b65f:	dec    %r8d
 3c1b662:	shr    $1,%sil
 3c1b665:	lea    (%r8,%r8,2),%rdx
 3c1b669:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1b670:	kmovd  %k0,%eax
 3c1b674:	and    %sil,%al
 3c1b677:	cmpq   $0xffffffffffffffff,(%r9)
 3c1b67b:	mov    (%rcx),%rdi
 3c1b67e:	mov    (%rcx,%rdx,8),%rdx
 3c1b682:	jne    3c1b687 <foreign_debug_check_mixed_batch+0x447>
 3c1b684:	mov    %rdi,(%r9)
 3c1b687:	movzbl %bpl,%ecx
 3c1b68b:	xor    %r10d,%r10d
 3c1b68e:	bt     %r8d,%ecx
 3c1b692:	mov    $0xffffffffffffffff,%r8
 3c1b699:	setb   %r10b
 3c1b69d:	lea    0x4(%rdx,%r10,4),%rdx
 3c1b6a2:	mov    0x8(%r9),%r10
 3c1b6a6:	cmp    %r10,%rdi
 3c1b6a9:	cmovb  %r8,%rdx
 3c1b6ad:	cmp    %al,%sil
 3c1b6b0:	cmovne %r8,%rdx
 3c1b6b4:	cmp    $0xffffffffffffffff,%r10
 3c1b6b8:	cmove  %r10,%rdx
 3c1b6bc:	mov    %rdx,0x8(%r9)
 3c1b6c0:	jmp    3c1b571 <foreign_debug_check_mixed_batch+0x331>
 3c1b6c5:	mov    $0x410,%bp
 3c1b6c9:	vmovdqa -0x37ba051(%rip),%ymm7        # 461680 <foreign_order_sort.masks8+0xfc0>
 3c1b6d1:	vmovdqa -0x37ba079(%rip),%ymm3        # 461660 <foreign_order_sort.masks8+0xfa0>
 3c1b6d9:	kmovd  %ebp,%k5
 3c1b6dd:	mov    $0x4104,%bp
 3c1b6e1:	vmovdqu32 0x8c(%r10),%zmm4{%k5}{z}
 3c1b6eb:	kmovd  %ebp,%k5
 3c1b6ef:	mov    $0x1041,%bp
 3c1b6f3:	vmovdqu32 0x4c(%r10),%zmm5{%k5}{z}
 3c1b6fd:	kmovd  %ebp,%k5
 3c1b701:	vmovdqu32 0xc(%r10),%zmm6{%k5}{z}
 3c1b70b:	kxnorb %k0,%k0,%k5
 3c1b70f:	vpermi2d %zmm5,%zmm6,%zmm7
 3c1b715:	vpermt2d %zmm4,%zmm3,%zmm7
 3c1b71b:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b71f:	vpmovzxdq %ymm7,%zmm4
 3c1b725:	vpgatherqq (%r14,%zmm4,8),%zmm3{%k5}
 3c1b72c:	mov    $0x1,%r14b
 3c1b72f:	jmp    3c1b397 <foreign_debug_check_mixed_batch+0x157>
 3c1b734:	mov    0xc(%r10),%r15d
 3c1b738:	mov    (%r14,%r15,8),%rbp
 3c1b73c:	test   $0x2,%r11b
 3c1b740:	jne    3c1b746 <foreign_debug_check_mixed_batch+0x506>
 3c1b742:	xor    %edi,%edi
 3c1b744:	jmp    3c1b74e <foreign_debug_check_mixed_batch+0x50e>
 3c1b746:	mov    0x24(%r10),%r15d
 3c1b74a:	mov    (%r14,%r15,8),%rdi
 3c1b74e:	test   $0x4,%r11b
 3c1b752:	jne    3c1b75f <foreign_debug_check_mixed_batch+0x51f>
 3c1b754:	movq   $0x0,0x10(%rsp)
 3c1b75d:	jmp    3c1b76c <foreign_debug_check_mixed_batch+0x52c>
 3c1b75f:	mov    0x3c(%r10),%r15d
 3c1b763:	mov    (%r14,%r15,8),%r15
 3c1b767:	mov    %r15,0x10(%rsp)
 3c1b76c:	test   $0x8,%r11b
 3c1b770:	jne    3c1b777 <foreign_debug_check_mixed_batch+0x537>
 3c1b772:	xor    %r15d,%r15d
 3c1b775:	jmp    3c1b77f <foreign_debug_check_mixed_batch+0x53f>
 3c1b777:	mov    0x54(%r10),%r15d
 3c1b77b:	mov    (%r14,%r15,8),%r15
 3c1b77f:	test   $0x10,%r11b
 3c1b783:	jne    3c1b790 <foreign_debug_check_mixed_batch+0x550>
 3c1b785:	movq   $0x0,0x8(%rsp)
 3c1b78e:	jmp    3c1b7a3 <foreign_debug_check_mixed_batch+0x563>
 3c1b790:	mov    %r15,%r13
 3c1b793:	mov    0x6c(%r10),%r15d
 3c1b797:	mov    (%r14,%r15,8),%r15
 3c1b79b:	mov    %r15,0x8(%rsp)
 3c1b7a0:	mov    %r13,%r15
 3c1b7a3:	mov    %r12d,0x4(%rsp)
 3c1b7a8:	mov    %r9,0x18(%rsp)
 3c1b7ad:	test   $0x20,%r11b
 3c1b7b1:	jne    3c1b7b8 <foreign_debug_check_mixed_batch+0x578>
 3c1b7b3:	xor    %r12d,%r12d
 3c1b7b6:	jmp    3c1b7c3 <foreign_debug_check_mixed_batch+0x583>
 3c1b7b8:	mov    0x84(%r10),%r12d
 3c1b7bf:	mov    (%r14,%r12,8),%r12
 3c1b7c3:	test   $0x40,%r11b
 3c1b7c7:	jne    3c1b7ce <foreign_debug_check_mixed_batch+0x58e>
 3c1b7c9:	xor    %r13d,%r13d
 3c1b7cc:	jmp    3c1b7d9 <foreign_debug_check_mixed_batch+0x599>
 3c1b7ce:	mov    0x9c(%r10),%r13d
 3c1b7d5:	mov    (%r14,%r13,8),%r13
 3c1b7d9:	test   %r11b,%r11b
 3c1b7dc:	js     3c1b7e3 <foreign_debug_check_mixed_batch+0x5a3>
 3c1b7de:	xor    %r14d,%r14d
 3c1b7e1:	jmp    3c1b800 <foreign_debug_check_mixed_batch+0x5c0>
 3c1b7e3:	mov    %r15,%r9
 3c1b7e6:	mov    %rdi,%r15
 3c1b7e9:	mov    %rbp,%rdi
 3c1b7ec:	mov    0xb4(%r10),%ebp
 3c1b7f3:	mov    (%r14,%rbp,8),%r14
 3c1b7f7:	mov    %rdi,%rbp
 3c1b7fa:	mov    %r15,%rdi
 3c1b7fd:	mov    %r9,%r15
 3c1b800:	vmovq  0x8(%rsp),%xmm5
 3c1b806:	vmovq  %r14,%xmm3
 3c1b80b:	vmovq  %r13,%xmm4
 3c1b810:	mov    0x18(%rsp),%r9
 3c1b815:	vmovq  %rbp,%xmm6
 3c1b81a:	mov    $0x1,%r14b
 3c1b81d:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c1b821:	vmovq  %r12,%xmm4
 3c1b826:	mov    0x4(%rsp),%r12d
 3c1b82b:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1b82f:	vmovq  0x10(%rsp),%xmm5
 3c1b835:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c1b83b:	vmovq  %r15,%xmm4
 3c1b840:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1b844:	vmovq  %rdi,%xmm5
 3c1b849:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c1b84d:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c1b853:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c1b85a:	jmp    3c1b397 <foreign_debug_check_mixed_batch+0x157>
 3c1b85f:	int3
