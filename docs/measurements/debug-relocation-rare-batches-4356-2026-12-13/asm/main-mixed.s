0000000003c1e5c0 <foreign_debug_check_mixed_batch>:
 3c1e5c0:	push   %rbp
 3c1e5c1:	push   %r15
 3c1e5c3:	push   %r14
 3c1e5c5:	push   %r13
 3c1e5c7:	push   %r12
 3c1e5c9:	push   %rbx
 3c1e5ca:	sub    $0x48,%rsp
 3c1e5ce:	vxorps %xmm3,%xmm3,%xmm3
 3c1e5d2:	vmovups %ymm3,0x10(%rdi)
 3c1e5d7:	vmovups %ymm3,(%rdi)
 3c1e5db:	vpandq -0x37beba5(%rip){1to8},%zmm1,%zmm3        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e5e5:	vpsrlq $0x20,%zmm1,%zmm4
 3c1e5ec:	vpbroadcastq -0x37bebee(%rip),%zmm1        # 45fa08 <foreign_debug_test_merge.lane_counts+0x748>
 3c1e5f6:	mov    $0xff,%eax
 3c1e5fb:	mov    %rdi,%rbx
 3c1e5fe:	vpcmpeqq -0x37bec20(%rip){1to8},%zmm3,%k2        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x728>
 3c1e608:	vpcmpeqq -0x37bec1a(%rip){1to8},%zmm3,%k4        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x738>
 3c1e612:	vpcmpeqq -0x37bec2c(%rip){1to8},%zmm3,%k5        # 45f9f0 <foreign_debug_test_merge.lane_counts+0x730>
 3c1e61c:	vpcmpeqq -0x37bec26(%rip){1to8},%zmm3,%k0        # 45fa00 <foreign_debug_test_merge.lane_counts+0x740>
 3c1e626:	bzhi   %r8d,%eax,%eax
 3c1e62b:	kmovd  %eax,%k1
 3c1e62f:	vptestmq %zmm4,%zmm4,%k3{%k1}
 3c1e635:	kmovd  %k3,%edi
 3c1e639:	vpxor  %xmm3,%xmm3,%xmm3
 3c1e63d:	korb   %k4,%k2,%k6
 3c1e641:	korb   %k5,%k0,%k5
 3c1e645:	kandb  %k1,%k6,%k2
 3c1e649:	korb   %k6,%k5,%k5
 3c1e64d:	vpbroadcastq -0x37bec47(%rip),%zmm1{%k2}        # 45fa10 <foreign_debug_test_merge.lane_counts+0x750>
 3c1e657:	kandb  %k1,%k5,%k5
 3c1e65b:	kmovd  %k5,%r10d
 3c1e65f:	cmp    %al,%r10b
 3c1e662:	jne    3c1e6f0 <foreign_debug_check_mixed_batch+0x130>
 3c1e668:	vpbroadcastq 0x10(%rsi),%zmm5
 3c1e66f:	vpsubq %zmm0,%zmm5,%zmm6
 3c1e675:	vpcmpnltuq %zmm0,%zmm5,%k5
 3c1e67c:	vpcmpleuq %zmm6,%zmm1,%k5{%k5}
 3c1e683:	kandb  %k1,%k5,%k5
 3c1e687:	kmovd  %k5,%r10d
 3c1e68b:	cmp    %al,%r10b
 3c1e68e:	jne    3c1e6f0 <foreign_debug_check_mixed_batch+0x130>
 3c1e690:	mov    (%rsi),%r10
 3c1e693:	mov    0x80(%r10),%r10d
 3c1e69a:	vpbroadcastq %r10,%zmm5
 3c1e6a0:	vpcmpgtq %zmm4,%zmm5,%k5{%k1}
 3c1e6a6:	kmovd  %k5,%r10d
 3c1e6aa:	cmp    %al,%r10b
 3c1e6ad:	sete   %r11b
 3c1e6b1:	jne    3c1e6f3 <foreign_debug_check_mixed_batch+0x133>
 3c1e6b3:	test   %dil,%dil
 3c1e6b6:	je     3c1e6f3 <foreign_debug_check_mixed_batch+0x133>
 3c1e6b8:	cmp    $0xff,%dil
 3c1e6bc:	jne    3c1e8e4 <foreign_debug_check_mixed_batch+0x324>
 3c1e6c2:	vpbroadcastq %xmm4,%zmm3
 3c1e6c8:	vpcmpneqq %zmm3,%zmm4,%k5
 3c1e6cf:	kmovd  %k5,%r10d
 3c1e6d3:	test   %r10b,%r10b
 3c1e6d6:	jne    3c1e8e4 <foreign_debug_check_mixed_batch+0x324>
 3c1e6dc:	mov    0xc(%rdx),%r10d
 3c1e6e0:	mov    0x20(%rsi),%r11
 3c1e6e4:	vpbroadcastq (%r11,%r10,8),%zmm3
 3c1e6eb:	jmp    3c1ea72 <foreign_debug_check_mixed_batch+0x4b2>
 3c1e6f0:	xor    %r11d,%r11d
 3c1e6f3:	korb   %k0,%k4,%k4
 3c1e6f7:	vpsrlq $0x3d,%zmm3,%zmm4
 3c1e6fe:	kandb  %k1,%k4,%k4
 3c1e702:	kmovd  %k4,%r10d
 3c1e706:	test   %r11b,%r11b
 3c1e709:	je     3c1e7ad <foreign_debug_check_mixed_batch+0x1ed>
 3c1e70f:	vpcmpeqq -0x37becf9(%rip){1to8},%zmm4,%k4{%k3}        # 45fa20 <foreign_debug_test_merge.lane_counts+0x760>
 3c1e719:	kmovd  %k4,%ebp
 3c1e71d:	test   %bpl,%bpl
 3c1e720:	je     3c1e7ad <foreign_debug_check_mixed_batch+0x1ed>
 3c1e726:	vpsrlq $0x20,%zmm3,%zmm5
 3c1e72d:	vpandq -0x37bed0f(%rip){1to8},%zmm5,%zmm6        # 45fa28 <foreign_debug_test_merge.lane_counts+0x768>
 3c1e737:	movzbl %bpl,%r11d
 3c1e73b:	tzcnt  %r11d,%r11d
 3c1e740:	vpbroadcastq %r11,%zmm5
 3c1e746:	vpermq %zmm6,%zmm5,%zmm5
 3c1e74c:	vpcmpeqq %zmm5,%zmm6,%k5{%k4}
 3c1e752:	kmovd  %k5,%r11d
 3c1e756:	cmp    %bpl,%r11b
 3c1e759:	jne    3c1e828 <foreign_debug_check_mixed_batch+0x268>
 3c1e75f:	vpandq -0x37bed29(%rip){1to8},%zmm3,%zmm7        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e769:	vptestmq -0x37bed43(%rip){1to8},%zmm3,%k5{%k4}        # 45fa30 <foreign_debug_test_merge.lane_counts+0x770>
 3c1e773:	mov    0x30(%rsi),%r11
 3c1e777:	vmovq  %xmm5,%r14
 3c1e77c:	lea    (%r14,%r14,4),%r14
 3c1e780:	shl    $0x4,%r14
 3c1e784:	vpaddq %zmm2,%zmm7,%zmm6
 3c1e78a:	vmovdqa64 %zmm7,%zmm6{%k5}
 3c1e790:	vpcmpleuq 0x10(%r11,%r14,1){1to8},%zmm6,%k4{%k4}
 3c1e799:	kmovd  %k4,%r11d
 3c1e79d:	cmp    %bpl,%r11b
 3c1e7a0:	jne    3c1e828 <foreign_debug_check_mixed_batch+0x268>
 3c1e7a6:	and    %r10b,%bpl
 3c1e7a9:	je     3c1e7b2 <foreign_debug_check_mixed_batch+0x1f2>
 3c1e7ab:	jmp    3c1e828 <foreign_debug_check_mixed_batch+0x268>
 3c1e7ad:	test   %r11b,%r11b
 3c1e7b0:	je     3c1e828 <foreign_debug_check_mixed_batch+0x268>
 3c1e7b2:	vpcmpeqq -0x37bedd4(%rip){1to8},%zmm4,%k4{%k3}        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x728>
 3c1e7bc:	vpcmpeqq -0x37bedbe(%rip){1to8},%zmm4,%k3{%k3}        # 45fa08 <foreign_debug_test_merge.lane_counts+0x748>
 3c1e7c6:	kmovd  %k4,%r11d
 3c1e7ca:	kmovd  %k3,%ebp
 3c1e7ce:	and    %r11b,%r10b
 3c1e7d1:	or     %bpl,%r10b
 3c1e7d4:	jne    3c1e828 <foreign_debug_check_mixed_batch+0x268>
 3c1e7d6:	vpandq -0x37bedc8(%rip){1to8},%zmm3,%zmm3        # 45fa18 <foreign_debug_test_merge.lane_counts+0x758>
 3c1e7e0:	not    %dil
 3c1e7e3:	kmovd  %k2,%r10d
 3c1e7e7:	kandb  %k1,%k0,%k1
 3c1e7eb:	kmovd  %edi,%k2
 3c1e7ef:	or     %r11b,%dil
 3c1e7f2:	mov    %r10d,%r11d
 3c1e7f5:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c1e7fb:	not    %r11b
 3c1e7fe:	and    %al,%dil
 3c1e801:	and    %r11b,%dil
 3c1e804:	vpaddq %zmm2,%zmm3,%zmm4{%k4}
 3c1e80a:	vpaddq -0x37beddc(%rip){1to8},%zmm4,%zmm4{%k1}        # 45fa38 <foreign_debug_test_merge.lane_counts+0x778>
 3c1e814:	vpcmpnleuq -0x37beddf(%rip){1to8},%zmm4,%k0        # 45fa40 <foreign_debug_test_merge.lane_counts+0x780>
 3c1e81f:	kmovd  %k0,%r11d
 3c1e823:	test   %dil,%r11b
 3c1e826:	je     3c1e86b <foreign_debug_check_mixed_batch+0x2ab>
 3c1e828:	mov    %r8d,%eax
 3c1e82b:	add    %rcx,%rax
 3c1e82e:	lea    0x18(%rsp),%rdi
 3c1e833:	mov    %rcx,%rdx
 3c1e836:	mov    %r9,%r8
 3c1e839:	mov    %rax,%rcx
 3c1e83c:	vzeroupper
 3c1e83f:	call   3c1ea80 <foreign_debug_check>
 3c1e844:	vmovdqu 0x28(%rsp),%ymm1
 3c1e84a:	vmovdqu 0x18(%rsp),%ymm0
 3c1e850:	vmovdqu %ymm1,0x10(%rbx)
 3c1e855:	vmovdqu %ymm0,(%rbx)
 3c1e859:	add    $0x48,%rsp
 3c1e85d:	pop    %rbx
 3c1e85e:	pop    %r12
 3c1e860:	pop    %r13
 3c1e862:	pop    %r14
 3c1e864:	pop    %r15
 3c1e866:	pop    %rbp
 3c1e867:	vzeroupper
 3c1e86a:	ret
 3c1e86b:	vmovdqa64 -0x37c8bf5(%rip),%zmm2        # 455c80 <link_test_kinds.counts+0x59a0>
 3c1e875:	vpaddq %zmm0,%zmm1,%zmm1
 3c1e87b:	dec    %r8d
 3c1e87e:	shr    $1,%al
 3c1e880:	mov    (%rdx),%rsi
 3c1e883:	lea    (%r8,%r8,2),%rdi
 3c1e887:	mov    (%rdx,%rdi,8),%rdx
 3c1e88b:	vpermq %zmm0,%zmm2,%zmm0
 3c1e891:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1e898:	kmovd  %k0,%ecx
 3c1e89c:	and    %al,%cl
 3c1e89e:	cmpq   $0xffffffffffffffff,(%r9)
 3c1e8a2:	jne    3c1e8a7 <foreign_debug_check_mixed_batch+0x2e7>
 3c1e8a4:	mov    %rsi,(%r9)
 3c1e8a7:	movzbl %r10b,%edi
 3c1e8ab:	xor    %r10d,%r10d
 3c1e8ae:	bt     %r8d,%edi
 3c1e8b2:	mov    $0xffffffffffffffff,%r8
 3c1e8b9:	setb   %r10b
 3c1e8bd:	lea    0x4(%rdx,%r10,4),%rdx
 3c1e8c2:	mov    0x8(%r9),%r10
 3c1e8c6:	cmp    %r10,%rsi
 3c1e8c9:	cmovb  %r8,%rdx
 3c1e8cd:	cmp    %cl,%al
 3c1e8cf:	cmovne %r8,%rdx
 3c1e8d3:	cmp    $0xffffffffffffffff,%r10
 3c1e8d7:	cmove  %r10,%rdx
 3c1e8db:	mov    %rdx,0x8(%r9)
 3c1e8df:	jmp    3c1e859 <foreign_debug_check_mixed_batch+0x299>
 3c1e8e4:	mov    0x20(%rsi),%r10
 3c1e8e8:	cmp    $0xff,%dil
 3c1e8ec:	je     3c1e8f9 <foreign_debug_check_mixed_batch+0x339>
 3c1e8ee:	test   $0x1,%dil
 3c1e8f2:	jne    3c1e96b <foreign_debug_check_mixed_batch+0x3ab>
 3c1e8f4:	xor    %r14d,%r14d
 3c1e8f7:	jmp    3c1e973 <foreign_debug_check_mixed_batch+0x3b3>
 3c1e8f9:	mov    $0x410,%r11w
 3c1e8fe:	vmovdqa -0x37bd326(%rip),%ymm7        # 4615e0 <foreign_order_sort.masks8+0xfc0>
 3c1e906:	vmovdqa -0x37bd34e(%rip),%ymm3        # 4615c0 <foreign_order_sort.masks8+0xfa0>
 3c1e90e:	kmovd  %r11d,%k5
 3c1e913:	mov    $0x4104,%r11w
 3c1e918:	vmovdqu32 0x8c(%rdx),%zmm4{%k5}{z}
 3c1e922:	kmovd  %r11d,%k5
 3c1e927:	mov    $0x1041,%r11w
 3c1e92c:	vmovdqu32 0x4c(%rdx),%zmm5{%k5}{z}
 3c1e936:	kmovd  %r11d,%k5
 3c1e93b:	vmovdqu32 0xc(%rdx),%zmm6{%k5}{z}
 3c1e945:	kxnorb %k0,%k0,%k5
 3c1e949:	vpermi2d %zmm5,%zmm6,%zmm7
 3c1e94f:	vpermt2d %zmm4,%zmm3,%zmm7
 3c1e955:	vpxor  %xmm3,%xmm3,%xmm3
 3c1e959:	vpmovzxdq %ymm7,%zmm4
 3c1e95f:	vpgatherqq (%r10,%zmm4,8),%zmm3{%k5}
 3c1e966:	jmp    3c1ea72 <foreign_debug_check_mixed_batch+0x4b2>
 3c1e96b:	mov    0xc(%rdx),%r11d
 3c1e96f:	mov    (%r10,%r11,8),%r14
 3c1e973:	test   $0x2,%dil
 3c1e977:	jne    3c1e97e <foreign_debug_check_mixed_batch+0x3be>
 3c1e979:	xor    %r15d,%r15d
 3c1e97c:	jmp    3c1e986 <foreign_debug_check_mixed_batch+0x3c6>
 3c1e97e:	mov    0x24(%rdx),%r11d
 3c1e982:	mov    (%r10,%r11,8),%r15
 3c1e986:	test   $0x4,%dil
 3c1e98a:	jne    3c1e991 <foreign_debug_check_mixed_batch+0x3d1>
 3c1e98c:	xor    %r12d,%r12d
 3c1e98f:	jmp    3c1e999 <foreign_debug_check_mixed_batch+0x3d9>
 3c1e991:	mov    0x3c(%rdx),%r11d
 3c1e995:	mov    (%r10,%r11,8),%r12
 3c1e999:	test   $0x8,%dil
 3c1e99d:	jne    3c1e9a4 <foreign_debug_check_mixed_batch+0x3e4>
 3c1e99f:	xor    %r13d,%r13d
 3c1e9a2:	jmp    3c1e9ac <foreign_debug_check_mixed_batch+0x3ec>
 3c1e9a4:	mov    0x54(%rdx),%r11d
 3c1e9a8:	mov    (%r10,%r11,8),%r13
 3c1e9ac:	test   $0x10,%dil
 3c1e9b0:	jne    3c1e9bd <foreign_debug_check_mixed_batch+0x3fd>
 3c1e9b2:	movq   $0x0,0x8(%rsp)
 3c1e9bb:	jmp    3c1e9ca <foreign_debug_check_mixed_batch+0x40a>
 3c1e9bd:	mov    0x6c(%rdx),%r11d
 3c1e9c1:	mov    (%r10,%r11,8),%r11
 3c1e9c5:	mov    %r11,0x8(%rsp)
 3c1e9ca:	test   $0x20,%dil
 3c1e9ce:	jne    3c1e9d4 <foreign_debug_check_mixed_batch+0x414>
 3c1e9d0:	xor    %ebp,%ebp
 3c1e9d2:	jmp    3c1e9df <foreign_debug_check_mixed_batch+0x41f>
 3c1e9d4:	mov    0x84(%rdx),%r11d
 3c1e9db:	mov    (%r10,%r11,8),%rbp
 3c1e9df:	test   $0x40,%dil
 3c1e9e3:	jne    3c1e9ea <foreign_debug_check_mixed_batch+0x42a>
 3c1e9e5:	xor    %r11d,%r11d
 3c1e9e8:	jmp    3c1e9f5 <foreign_debug_check_mixed_batch+0x435>
 3c1e9ea:	mov    0x9c(%rdx),%r11d
 3c1e9f1:	mov    (%r10,%r11,8),%r11
 3c1e9f5:	test   %dil,%dil
 3c1e9f8:	js     3c1e9ff <foreign_debug_check_mixed_batch+0x43f>
 3c1e9fa:	xor    %r10d,%r10d
 3c1e9fd:	jmp    3c1ea26 <foreign_debug_check_mixed_batch+0x466>
 3c1e9ff:	mov    %r13,0x10(%rsp)
 3c1ea04:	mov    %r12,%r13
 3c1ea07:	mov    %r15,%r12
 3c1ea0a:	mov    %r14,%r15
 3c1ea0d:	mov    0xb4(%rdx),%r14d
 3c1ea14:	mov    (%r10,%r14,8),%r10
 3c1ea18:	mov    %r15,%r14
 3c1ea1b:	mov    %r12,%r15
 3c1ea1e:	mov    %r13,%r12
 3c1ea21:	mov    0x10(%rsp),%r13
 3c1ea26:	vmovq  0x8(%rsp),%xmm5
 3c1ea2c:	vmovq  %r10,%xmm3
 3c1ea31:	vmovq  %r11,%xmm4
 3c1ea36:	vmovq  %r14,%xmm6
 3c1ea3b:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c1ea3f:	vmovq  %rbp,%xmm4
 3c1ea44:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1ea48:	vmovq  %r12,%xmm5
 3c1ea4d:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c1ea53:	vmovq  %r13,%xmm4
 3c1ea58:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1ea5c:	vmovq  %r15,%xmm5
 3c1ea61:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c1ea65:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c1ea6b:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c1ea72:	mov    $0x1,%r11b
 3c1ea75:	jmp    3c1e6f3 <foreign_debug_check_mixed_batch+0x133>
 3c1ea7a:	int3
 3c1ea7b:	int3
 3c1ea7c:	int3
 3c1ea7d:	int3
 3c1ea7e:	int3
 3c1ea7f:	int3
