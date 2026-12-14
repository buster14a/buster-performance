0000000003c1e3e0 <foreign_debug_check_mixed_batch>:
 3c1e3e0:	push   %rbp
 3c1e3e1:	push   %r15
 3c1e3e3:	push   %r14
 3c1e3e5:	push   %r13
 3c1e3e7:	push   %r12
 3c1e3e9:	push   %rbx
 3c1e3ea:	sub    $0x48,%rsp
 3c1e3ee:	vxorps %xmm3,%xmm3,%xmm3
 3c1e3f2:	vmovups %ymm3,0x10(%rdi)
 3c1e3f7:	vmovups %ymm3,(%rdi)
 3c1e3fb:	vpandq -0x37be9c5(%rip){1to8},%zmm1,%zmm3        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e405:	vpsrlq $0x20,%zmm1,%zmm4
 3c1e40c:	vpbroadcastq -0x37bea0e(%rip),%zmm1        # 45fa08 <foreign_debug_test_merge.lane_counts+0x748>
 3c1e416:	mov    $0xff,%eax
 3c1e41b:	mov    %rdi,%rbx
 3c1e41e:	vpcmpeqq -0x37bea40(%rip){1to8},%zmm3,%k2        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x728>
 3c1e428:	vpcmpeqq -0x37bea3a(%rip){1to8},%zmm3,%k4        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x738>
 3c1e432:	vpcmpeqq -0x37bea4c(%rip){1to8},%zmm3,%k5        # 45f9f0 <foreign_debug_test_merge.lane_counts+0x730>
 3c1e43c:	vpcmpeqq -0x37bea46(%rip){1to8},%zmm3,%k0        # 45fa00 <foreign_debug_test_merge.lane_counts+0x740>
 3c1e446:	bzhi   %r8d,%eax,%eax
 3c1e44b:	kmovd  %eax,%k1
 3c1e44f:	vptestmq %zmm4,%zmm4,%k3{%k1}
 3c1e455:	kmovd  %k3,%edi
 3c1e459:	vpxor  %xmm3,%xmm3,%xmm3
 3c1e45d:	korb   %k4,%k2,%k6
 3c1e461:	korb   %k5,%k0,%k5
 3c1e465:	kandb  %k1,%k6,%k2
 3c1e469:	korb   %k6,%k5,%k5
 3c1e46d:	vpbroadcastq -0x37bea67(%rip),%zmm1{%k2}        # 45fa10 <foreign_debug_test_merge.lane_counts+0x750>
 3c1e477:	kandb  %k1,%k5,%k5
 3c1e47b:	kmovd  %k5,%r10d
 3c1e47f:	cmp    %al,%r10b
 3c1e482:	jne    3c1e510 <foreign_debug_check_mixed_batch+0x130>
 3c1e488:	vpbroadcastq 0x10(%rsi),%zmm5
 3c1e48f:	vpsubq %zmm0,%zmm5,%zmm6
 3c1e495:	vpcmpnltuq %zmm0,%zmm5,%k5
 3c1e49c:	vpcmpleuq %zmm6,%zmm1,%k5{%k5}
 3c1e4a3:	kandb  %k1,%k5,%k5
 3c1e4a7:	kmovd  %k5,%r10d
 3c1e4ab:	cmp    %al,%r10b
 3c1e4ae:	jne    3c1e510 <foreign_debug_check_mixed_batch+0x130>
 3c1e4b0:	mov    (%rsi),%r10
 3c1e4b3:	mov    0x80(%r10),%r10d
 3c1e4ba:	vpbroadcastq %r10,%zmm5
 3c1e4c0:	vpcmpgtq %zmm4,%zmm5,%k5{%k1}
 3c1e4c6:	kmovd  %k5,%r10d
 3c1e4ca:	cmp    %al,%r10b
 3c1e4cd:	sete   %r11b
 3c1e4d1:	jne    3c1e513 <foreign_debug_check_mixed_batch+0x133>
 3c1e4d3:	test   %dil,%dil
 3c1e4d6:	je     3c1e513 <foreign_debug_check_mixed_batch+0x133>
 3c1e4d8:	cmp    $0xff,%dil
 3c1e4dc:	jne    3c1e704 <foreign_debug_check_mixed_batch+0x324>
 3c1e4e2:	vpbroadcastq %xmm4,%zmm3
 3c1e4e8:	vpcmpneqq %zmm3,%zmm4,%k5
 3c1e4ef:	kmovd  %k5,%r10d
 3c1e4f3:	test   %r10b,%r10b
 3c1e4f6:	jne    3c1e704 <foreign_debug_check_mixed_batch+0x324>
 3c1e4fc:	mov    0xc(%rdx),%r10d
 3c1e500:	mov    0x20(%rsi),%r11
 3c1e504:	vpbroadcastq (%r11,%r10,8),%zmm3
 3c1e50b:	jmp    3c1e892 <foreign_debug_check_mixed_batch+0x4b2>
 3c1e510:	xor    %r11d,%r11d
 3c1e513:	korb   %k0,%k4,%k4
 3c1e517:	vpsrlq $0x3d,%zmm3,%zmm4
 3c1e51e:	kandb  %k1,%k4,%k4
 3c1e522:	kmovd  %k4,%r10d
 3c1e526:	test   %r11b,%r11b
 3c1e529:	je     3c1e5cd <foreign_debug_check_mixed_batch+0x1ed>
 3c1e52f:	vpcmpeqq -0x37beb19(%rip){1to8},%zmm4,%k4{%k3}        # 45fa20 <foreign_debug_test_merge.lane_counts+0x760>
 3c1e539:	kmovd  %k4,%ebp
 3c1e53d:	test   %bpl,%bpl
 3c1e540:	je     3c1e5cd <foreign_debug_check_mixed_batch+0x1ed>
 3c1e546:	vpsrlq $0x20,%zmm3,%zmm5
 3c1e54d:	vpandq -0x37beb2f(%rip){1to8},%zmm5,%zmm6        # 45fa28 <foreign_debug_test_merge.lane_counts+0x768>
 3c1e557:	movzbl %bpl,%r11d
 3c1e55b:	tzcnt  %r11d,%r11d
 3c1e560:	vpbroadcastq %r11,%zmm5
 3c1e566:	vpermq %zmm6,%zmm5,%zmm5
 3c1e56c:	vpcmpeqq %zmm5,%zmm6,%k5{%k4}
 3c1e572:	kmovd  %k5,%r11d
 3c1e576:	cmp    %bpl,%r11b
 3c1e579:	jne    3c1e648 <foreign_debug_check_mixed_batch+0x268>
 3c1e57f:	vpandq -0x37beb49(%rip){1to8},%zmm3,%zmm7        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e589:	vptestmq -0x37beb63(%rip){1to8},%zmm3,%k5{%k4}        # 45fa30 <foreign_debug_test_merge.lane_counts+0x770>
 3c1e593:	mov    0x30(%rsi),%r11
 3c1e597:	vmovq  %xmm5,%r14
 3c1e59c:	lea    (%r14,%r14,4),%r14
 3c1e5a0:	shl    $0x4,%r14
 3c1e5a4:	vpaddq %zmm2,%zmm7,%zmm6
 3c1e5aa:	vmovdqa64 %zmm7,%zmm6{%k5}
 3c1e5b0:	vpcmpleuq 0x10(%r11,%r14,1){1to8},%zmm6,%k4{%k4}
 3c1e5b9:	kmovd  %k4,%r11d
 3c1e5bd:	cmp    %bpl,%r11b
 3c1e5c0:	jne    3c1e648 <foreign_debug_check_mixed_batch+0x268>
 3c1e5c6:	and    %r10b,%bpl
 3c1e5c9:	je     3c1e5d2 <foreign_debug_check_mixed_batch+0x1f2>
 3c1e5cb:	jmp    3c1e648 <foreign_debug_check_mixed_batch+0x268>
 3c1e5cd:	test   %r11b,%r11b
 3c1e5d0:	je     3c1e648 <foreign_debug_check_mixed_batch+0x268>
 3c1e5d2:	vpcmpeqq -0x37bebf4(%rip){1to8},%zmm4,%k4{%k3}        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x728>
 3c1e5dc:	vpcmpeqq -0x37bebde(%rip){1to8},%zmm4,%k3{%k3}        # 45fa08 <foreign_debug_test_merge.lane_counts+0x748>
 3c1e5e6:	kmovd  %k4,%r11d
 3c1e5ea:	kmovd  %k3,%ebp
 3c1e5ee:	and    %r11b,%r10b
 3c1e5f1:	or     %bpl,%r10b
 3c1e5f4:	jne    3c1e648 <foreign_debug_check_mixed_batch+0x268>
 3c1e5f6:	vpandq -0x37bebe8(%rip){1to8},%zmm3,%zmm3        # 45fa18 <foreign_debug_test_merge.lane_counts+0x758>
 3c1e600:	not    %dil
 3c1e603:	kmovd  %k2,%r10d
 3c1e607:	kandb  %k1,%k0,%k1
 3c1e60b:	kmovd  %edi,%k2
 3c1e60f:	or     %r11b,%dil
 3c1e612:	mov    %r10d,%r11d
 3c1e615:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c1e61b:	not    %r11b
 3c1e61e:	and    %al,%dil
 3c1e621:	and    %r11b,%dil
 3c1e624:	vpaddq %zmm2,%zmm3,%zmm4{%k4}
 3c1e62a:	vpaddq -0x37bebfc(%rip){1to8},%zmm4,%zmm4{%k1}        # 45fa38 <foreign_debug_test_merge.lane_counts+0x778>
 3c1e634:	vpcmpnleuq -0x37bebff(%rip){1to8},%zmm4,%k0        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e63f:	kmovd  %k0,%r11d
 3c1e643:	test   %dil,%r11b
 3c1e646:	je     3c1e68b <foreign_debug_check_mixed_batch+0x2ab>
 3c1e648:	mov    %r8d,%eax
 3c1e64b:	add    %rcx,%rax
 3c1e64e:	lea    0x18(%rsp),%rdi
 3c1e653:	mov    %rcx,%rdx
 3c1e656:	mov    %r9,%r8
 3c1e659:	mov    %rax,%rcx
 3c1e65c:	vzeroupper
 3c1e65f:	call   3c1e8a0 <foreign_debug_check>
 3c1e664:	vmovdqu 0x28(%rsp),%ymm1
 3c1e66a:	vmovdqu 0x18(%rsp),%ymm0
 3c1e670:	vmovdqu %ymm1,0x10(%rbx)
 3c1e675:	vmovdqu %ymm0,(%rbx)
 3c1e679:	add    $0x48,%rsp
 3c1e67d:	pop    %rbx
 3c1e67e:	pop    %r12
 3c1e680:	pop    %r13
 3c1e682:	pop    %r14
 3c1e684:	pop    %r15
 3c1e686:	pop    %rbp
 3c1e687:	vzeroupper
 3c1e68a:	ret
 3c1e68b:	vmovdqa64 -0x37c8a15(%rip),%zmm2        # 455c80 <link_test_kinds.counts+0x59a0>
 3c1e695:	vpaddq %zmm0,%zmm1,%zmm1
 3c1e69b:	dec    %r8d
 3c1e69e:	shr    $1,%al
 3c1e6a0:	mov    (%rdx),%rsi
 3c1e6a3:	lea    (%r8,%r8,2),%rdi
 3c1e6a7:	mov    (%rdx,%rdi,8),%rdx
 3c1e6ab:	vpermq %zmm0,%zmm2,%zmm0
 3c1e6b1:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1e6b8:	kmovd  %k0,%ecx
 3c1e6bc:	and    %al,%cl
 3c1e6be:	cmpq   $0xffffffffffffffff,(%r9)
 3c1e6c2:	jne    3c1e6c7 <foreign_debug_check_mixed_batch+0x2e7>
 3c1e6c4:	mov    %rsi,(%r9)
 3c1e6c7:	movzbl %r10b,%edi
 3c1e6cb:	xor    %r10d,%r10d
 3c1e6ce:	bt     %r8d,%edi
 3c1e6d2:	mov    $0xffffffffffffffff,%r8
 3c1e6d9:	setb   %r10b
 3c1e6dd:	lea    0x4(%rdx,%r10,4),%rdx
 3c1e6e2:	mov    0x8(%r9),%r10
 3c1e6e6:	cmp    %r10,%rsi
 3c1e6e9:	cmovb  %r8,%rdx
 3c1e6ed:	cmp    %cl,%al
 3c1e6ef:	cmovne %r8,%rdx
 3c1e6f3:	cmp    $0xffffffffffffffff,%r10
 3c1e6f7:	cmove  %r10,%rdx
 3c1e6fb:	mov    %rdx,0x8(%r9)
 3c1e6ff:	jmp    3c1e679 <foreign_debug_check_mixed_batch+0x299>
 3c1e704:	mov    0x20(%rsi),%r10
 3c1e708:	cmp    $0xff,%dil
 3c1e70c:	je     3c1e719 <foreign_debug_check_mixed_batch+0x339>
 3c1e70e:	test   $0x1,%dil
 3c1e712:	jne    3c1e78b <foreign_debug_check_mixed_batch+0x3ab>
 3c1e714:	xor    %r14d,%r14d
 3c1e717:	jmp    3c1e793 <foreign_debug_check_mixed_batch+0x3b3>
 3c1e719:	mov    $0x410,%r11w
 3c1e71e:	vmovdqa -0x37bd146(%rip),%ymm7        # 4615e0 <foreign_order_sort.masks8+0xfc0>
 3c1e726:	vmovdqa -0x37bd16e(%rip),%ymm3        # 4615c0 <foreign_order_sort.masks8+0xfa0>
 3c1e72e:	kmovd  %r11d,%k5
 3c1e733:	mov    $0x4104,%r11w
 3c1e738:	vmovdqu32 0x8c(%rdx),%zmm4{%k5}{z}
 3c1e742:	kmovd  %r11d,%k5
 3c1e747:	mov    $0x1041,%r11w
 3c1e74c:	vmovdqu32 0x4c(%rdx),%zmm5{%k5}{z}
 3c1e756:	kmovd  %r11d,%k5
 3c1e75b:	vmovdqu32 0xc(%rdx),%zmm6{%k5}{z}
 3c1e765:	kxnorb %k0,%k0,%k5
 3c1e769:	vpermi2d %zmm5,%zmm6,%zmm7
 3c1e76f:	vpermt2d %zmm4,%zmm3,%zmm7
 3c1e775:	vpxor  %xmm3,%xmm3,%xmm3
 3c1e779:	vpmovzxdq %ymm7,%zmm4
 3c1e77f:	vpgatherqq (%r10,%zmm4,8),%zmm3{%k5}
 3c1e786:	jmp    3c1e892 <foreign_debug_check_mixed_batch+0x4b2>
 3c1e78b:	mov    0xc(%rdx),%r11d
 3c1e78f:	mov    (%r10,%r11,8),%r14
 3c1e793:	test   $0x2,%dil
 3c1e797:	jne    3c1e79e <foreign_debug_check_mixed_batch+0x3be>
 3c1e799:	xor    %r15d,%r15d
 3c1e79c:	jmp    3c1e7a6 <foreign_debug_check_mixed_batch+0x3c6>
 3c1e79e:	mov    0x24(%rdx),%r11d
 3c1e7a2:	mov    (%r10,%r11,8),%r15
 3c1e7a6:	test   $0x4,%dil
 3c1e7aa:	jne    3c1e7b1 <foreign_debug_check_mixed_batch+0x3d1>
 3c1e7ac:	xor    %r12d,%r12d
 3c1e7af:	jmp    3c1e7b9 <foreign_debug_check_mixed_batch+0x3d9>
 3c1e7b1:	mov    0x3c(%rdx),%r11d
 3c1e7b5:	mov    (%r10,%r11,8),%r12
 3c1e7b9:	test   $0x8,%dil
 3c1e7bd:	jne    3c1e7c4 <foreign_debug_check_mixed_batch+0x3e4>
 3c1e7bf:	xor    %r13d,%r13d
 3c1e7c2:	jmp    3c1e7cc <foreign_debug_check_mixed_batch+0x3ec>
 3c1e7c4:	mov    0x54(%rdx),%r11d
 3c1e7c8:	mov    (%r10,%r11,8),%r13
 3c1e7cc:	test   $0x10,%dil
 3c1e7d0:	jne    3c1e7dd <foreign_debug_check_mixed_batch+0x3fd>
 3c1e7d2:	movq   $0x0,0x8(%rsp)
 3c1e7db:	jmp    3c1e7ea <foreign_debug_check_mixed_batch+0x40a>
 3c1e7dd:	mov    0x6c(%rdx),%r11d
 3c1e7e1:	mov    (%r10,%r11,8),%r11
 3c1e7e5:	mov    %r11,0x8(%rsp)
 3c1e7ea:	test   $0x20,%dil
 3c1e7ee:	jne    3c1e7f4 <foreign_debug_check_mixed_batch+0x414>
 3c1e7f0:	xor    %ebp,%ebp
 3c1e7f2:	jmp    3c1e7ff <foreign_debug_check_mixed_batch+0x41f>
 3c1e7f4:	mov    0x84(%rdx),%r11d
 3c1e7fb:	mov    (%r10,%r11,8),%rbp
 3c1e7ff:	test   $0x40,%dil
 3c1e803:	jne    3c1e80a <foreign_debug_check_mixed_batch+0x42a>
 3c1e805:	xor    %r11d,%r11d
 3c1e808:	jmp    3c1e815 <foreign_debug_check_mixed_batch+0x435>
 3c1e80a:	mov    0x9c(%rdx),%r11d
 3c1e811:	mov    (%r10,%r11,8),%r11
 3c1e815:	test   %dil,%dil
 3c1e818:	js     3c1e81f <foreign_debug_check_mixed_batch+0x43f>
 3c1e81a:	xor    %r10d,%r10d
 3c1e81d:	jmp    3c1e846 <foreign_debug_check_mixed_batch+0x466>
 3c1e81f:	mov    %r13,0x10(%rsp)
 3c1e824:	mov    %r12,%r13
 3c1e827:	mov    %r15,%r12
 3c1e82a:	mov    %r14,%r15
 3c1e82d:	mov    0xb4(%rdx),%r14d
 3c1e834:	mov    (%r10,%r14,8),%r10
 3c1e838:	mov    %r15,%r14
 3c1e83b:	mov    %r12,%r15
 3c1e83e:	mov    %r13,%r12
 3c1e841:	mov    0x10(%rsp),%r13
 3c1e846:	vmovq  0x8(%rsp),%xmm5
 3c1e84c:	vmovq  %r10,%xmm3
 3c1e851:	vmovq  %r11,%xmm4
 3c1e856:	vmovq  %r14,%xmm6
 3c1e85b:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c1e85f:	vmovq  %rbp,%xmm4
 3c1e864:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1e868:	vmovq  %r12,%xmm5
 3c1e86d:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c1e873:	vmovq  %r13,%xmm4
 3c1e878:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1e87c:	vmovq  %r15,%xmm5
 3c1e881:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c1e885:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c1e88b:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c1e892:	mov    $0x1,%r11b
 3c1e895:	jmp    3c1e513 <foreign_debug_check_mixed_batch+0x133>
 3c1e89a:	int3
 3c1e89b:	int3
 3c1e89c:	int3
 3c1e89d:	int3
 3c1e89e:	int3
 3c1e89f:	int3
