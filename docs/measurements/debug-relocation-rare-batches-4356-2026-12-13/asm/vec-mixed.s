0000000003c1b240 <foreign_debug_check_mixed_batch>:
 3c1b240:	push   %rbp
 3c1b241:	push   %r15
 3c1b243:	push   %r14
 3c1b245:	push   %r13
 3c1b247:	push   %r12
 3c1b249:	push   %rbx
 3c1b24a:	sub    $0x48,%rsp
 3c1b24e:	vpandq -0x37bb828(%rip){1to8},%zmm1,%zmm5        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b258:	mov    $0xff,%r15d
 3c1b25e:	vpsrlq $0x20,%zmm1,%zmm4
 3c1b265:	vpbroadcastq -0x37bb877(%rip),%zmm1        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b26f:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b273:	vmovdqu %ymm3,0x10(%rdi)
 3c1b278:	vmovdqu %ymm3,(%rdi)
 3c1b27c:	mov    %rdi,%rbx
 3c1b27f:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b283:	bzhi   %r8d,%r15d,%ebp
 3c1b288:	vpcmpeqq -0x37bb8ba(%rip){1to8},%zmm5,%k1        # 45f9d8 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b292:	vpcmpeqq -0x37bb8b4(%rip){1to8},%zmm5,%k5        # 45f9e8 <foreign_debug_test_merge.lane_counts+0x6a8>
 3c1b29c:	vpcmpeqq -0x37bb8c6(%rip){1to8},%zmm5,%k6        # 45f9e0 <foreign_debug_test_merge.lane_counts+0x6a0>
 3c1b2a6:	kmovd  %ebp,%k2
 3c1b2aa:	vptestmq %zmm4,%zmm4,%k4{%k2}
 3c1b2b0:	vptestnmq %zmm5,%zmm5,%k0{%k2}
 3c1b2b6:	kmovd  %k4,%r11d
 3c1b2ba:	korb   %k5,%k1,%k7
 3c1b2be:	kandb  %k2,%k7,%k3
 3c1b2c2:	vpbroadcastq -0x37bb8cc(%rip),%zmm1{%k3}        # 45fa00 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b2cc:	kmovd  %k0,%eax
 3c1b2d0:	vpcmpeqq -0x37bb8ea(%rip){1to8},%zmm5,%k0        # 45f9f0 <foreign_debug_test_merge.lane_counts+0x6b0>
 3c1b2da:	mov    %eax,%edi
 3c1b2dc:	not    %dil
 3c1b2df:	and    %bpl,%dil
 3c1b2e2:	kmovd  %edi,%k1
 3c1b2e6:	korb   %k6,%k0,%k6
 3c1b2ea:	korb   %k7,%k6,%k6
 3c1b2ee:	kandb  %k2,%k6,%k6
 3c1b2f2:	kmovd  %k6,%r14d
 3c1b2f6:	cmp    %r14b,%dil
 3c1b2f9:	jne    3c1b386 <foreign_debug_check_mixed_batch+0x146>
 3c1b2ff:	vpbroadcastq 0x10(%rsi),%zmm5
 3c1b306:	vpsubq %zmm0,%zmm5,%zmm6
 3c1b30c:	vpcmpnltuq %zmm0,%zmm5,%k6
 3c1b313:	vpcmpleuq %zmm6,%zmm1,%k6{%k6}
 3c1b31a:	kandb  %k1,%k6,%k6
 3c1b31e:	kmovd  %k6,%r14d
 3c1b322:	cmp    %r14b,%dil
 3c1b325:	jne    3c1b386 <foreign_debug_check_mixed_batch+0x146>
 3c1b327:	mov    (%rsi),%r14
 3c1b32a:	mov    0x80(%r14),%r14d
 3c1b331:	vpbroadcastq %r14,%zmm5
 3c1b337:	vpcmpgtq %zmm4,%zmm5,%k6{%k2}
 3c1b33d:	kmovd  %k6,%r14d
 3c1b341:	cmp    %bpl,%r14b
 3c1b344:	sete   %bpl
 3c1b348:	jne    3c1b388 <foreign_debug_check_mixed_batch+0x148>
 3c1b34a:	test   %r11b,%r11b
 3c1b34d:	je     3c1b388 <foreign_debug_check_mixed_batch+0x148>
 3c1b34f:	cmp    $0xff,%r11b
 3c1b353:	jne    3c1b5d1 <foreign_debug_check_mixed_batch+0x391>
 3c1b359:	vpbroadcastq %xmm4,%zmm3
 3c1b35f:	vpcmpneqq %zmm3,%zmm4,%k6
 3c1b366:	kmovd  %k6,%ebp
 3c1b36a:	test   %bpl,%bpl
 3c1b36d:	jne    3c1b5d1 <foreign_debug_check_mixed_batch+0x391>
 3c1b373:	mov    0xc(%rdx),%edx
 3c1b376:	mov    0x20(%rsi),%r14
 3c1b37a:	mov    $0x1,%bpl
 3c1b37d:	vpbroadcastq (%r14,%rdx,8),%zmm3
 3c1b384:	jmp    3c1b388 <foreign_debug_check_mixed_batch+0x148>
 3c1b386:	xor    %ebp,%ebp
 3c1b388:	mov    %edi,%r14d
 3c1b38b:	korb   %k0,%k5,%k5
 3c1b38f:	vpsrlq $0x3d,%zmm3,%zmm4
 3c1b396:	kandb  %k2,%k5,%k5
 3c1b39a:	and    %r11b,%r14b
 3c1b39d:	kmovd  %k5,%edx
 3c1b3a1:	kmovd  %r14d,%k5
 3c1b3a6:	test   %bpl,%bpl
 3c1b3a9:	je     3c1b470 <foreign_debug_check_mixed_batch+0x230>
 3c1b3af:	vpcmpeqq -0x37bb9a9(%rip){1to8},%zmm4,%k6{%k5}        # 45fa10 <foreign_debug_test_merge.lane_counts+0x6d0>
 3c1b3b9:	kmovd  %k6,%r14d
 3c1b3bd:	test   %r14b,%r14b
 3c1b3c0:	je     3c1b470 <foreign_debug_check_mixed_batch+0x230>
 3c1b3c6:	vpandq -0x37bb9a0(%rip){1to8},%zmm3,%zmm7        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b3d0:	vpsrlq $0x20,%zmm3,%zmm5
 3c1b3d7:	kmovb  %k6,%ebp
 3c1b3db:	vptestmq -0x37bb9cd(%rip){1to8},%zmm3,%k6{%k6}        # 45fa18 <foreign_debug_test_merge.lane_counts+0x6d8>
 3c1b3e5:	vpandq -0x37bb9cf(%rip){1to8},%zmm5,%zmm5        # 45fa20 <foreign_debug_test_merge.lane_counts+0x6e0>
 3c1b3ef:	mov    0x30(%rsi),%r12
 3c1b3f3:	mov    %r14d,%r13d
 3c1b3f6:	xor    %r15d,%r15d
 3c1b3f9:	vpaddq %zmm2,%zmm7,%zmm6
 3c1b3ff:	vmovdqa64 %zmm7,%zmm6{%k6}
 3c1b405:	data16 cs nopw 0x0(%rax,%rax,1)
 3c1b410:	movzbl %r13b,%r10d
 3c1b414:	xor    %r13d,%r13d
 3c1b417:	tzcnt  %r10d,%r13d
 3c1b41c:	kmovd  %r10d,%k6
 3c1b421:	vpbroadcastq %r13,%zmm7
 3c1b427:	vpermq %zmm5,%zmm7,%zmm7
 3c1b42d:	vmovq  %xmm7,%r13
 3c1b432:	vpcmpeqq %zmm7,%zmm5,%k6{%k6}
 3c1b438:	lea    0x0(%r13,%r13,4),%r13
 3c1b43d:	shl    $0x4,%r13
 3c1b441:	vpcmpleuq 0x10(%r12,%r13,1){1to8},%zmm6,%k7{%k6}
 3c1b44a:	knotb  %k6,%k6
 3c1b44e:	kmovb  %k7,%r13d
 3c1b452:	or     %r13d,%r15d
 3c1b455:	kmovd  %k6,%r13d
 3c1b459:	and    %r10b,%r13b
 3c1b45c:	jne    3c1b410 <foreign_debug_check_mixed_batch+0x1d0>
 3c1b45e:	cmp    %ebp,%r15d
 3c1b461:	mov    $0xff,%r15d
 3c1b467:	jne    3c1b4e8 <foreign_debug_check_mixed_batch+0x2a8>
 3c1b469:	and    %dl,%r14b
 3c1b46c:	je     3c1b475 <foreign_debug_check_mixed_batch+0x235>
 3c1b46e:	jmp    3c1b4e8 <foreign_debug_check_mixed_batch+0x2a8>
 3c1b470:	test   %bpl,%bpl
 3c1b473:	je     3c1b4e8 <foreign_debug_check_mixed_batch+0x2a8>
 3c1b475:	vpcmpeqq -0x37bbaa7(%rip){1to8},%zmm4,%k5{%k5}        # 45f9d8 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b47f:	vpcmpeqq -0x37bba91(%rip){1to8},%zmm4,%k4{%k4}        # 45f9f8 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b489:	kmovd  %k5,%ebp
 3c1b48d:	kmovd  %k4,%r10d
 3c1b491:	and    %bpl,%dl
 3c1b494:	or     %r10b,%dl
 3c1b497:	jne    3c1b4e8 <foreign_debug_check_mixed_batch+0x2a8>
 3c1b499:	vpandq -0x37bba9b(%rip){1to8},%zmm3,%zmm3        # 45fa08 <foreign_debug_test_merge.lane_counts+0x6c8>
 3c1b4a3:	not    %r11b
 3c1b4a6:	kmovd  %k3,%edx
 3c1b4aa:	kandb  %k2,%k0,%k2
 3c1b4ae:	kmovd  %r11d,%k3
 3c1b4b3:	not    %dl
 3c1b4b5:	or     %bpl,%r11b
 3c1b4b8:	vmovdqa64 %zmm2,%zmm4{%k3}{z}
 3c1b4be:	and    %dil,%dl
 3c1b4c1:	and    %r11b,%dl
 3c1b4c4:	vpaddq %zmm2,%zmm3,%zmm4{%k5}
 3c1b4ca:	vpaddq -0x37bbaac(%rip){1to8},%zmm4,%zmm4{%k2}        # 45fa28 <foreign_debug_test_merge.lane_counts+0x6e8>
 3c1b4d4:	vpcmpnleuq -0x37bbaaf(%rip){1to8},%zmm4,%k0        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b4df:	kmovd  %k0,%r10d
 3c1b4e3:	test   %dl,%r10b
 3c1b4e6:	je     3c1b52b <foreign_debug_check_mixed_batch+0x2eb>
 3c1b4e8:	mov    %r8d,%eax
 3c1b4eb:	add    %rcx,%rax
 3c1b4ee:	lea    0x18(%rsp),%rdi
 3c1b4f3:	mov    %rcx,%rdx
 3c1b4f6:	mov    %r9,%r8
 3c1b4f9:	mov    %rax,%rcx
 3c1b4fc:	vzeroupper
 3c1b4ff:	call   3c1b760 <foreign_debug_check>
 3c1b504:	vmovdqu 0x28(%rsp),%ymm1
 3c1b50a:	vmovdqu 0x18(%rsp),%ymm0
 3c1b510:	vmovdqu %ymm1,0x10(%rbx)
 3c1b515:	vmovdqu %ymm0,(%rbx)
 3c1b519:	add    $0x48,%rsp
 3c1b51d:	pop    %rbx
 3c1b51e:	pop    %r12
 3c1b520:	pop    %r13
 3c1b522:	pop    %r14
 3c1b524:	pop    %r15
 3c1b526:	pop    %rbp
 3c1b527:	vzeroupper
 3c1b52a:	ret
 3c1b52b:	vmovdqa64 -0x37c5b35(%rip),%zmm2        # 455a00 <link_test_kinds.counts+0x5720>
 3c1b535:	vpaddq %zmm0,%zmm1,%zmm1
 3c1b53b:	vpcompressq %zmm0,%zmm0{%k1}{z}
 3c1b541:	movzbl %dil,%ecx
 3c1b545:	mov    0x8(%r9),%r11
 3c1b549:	mov    (%r9),%r10
 3c1b54c:	mov    $0xffffffffffffffff,%rbx
 3c1b553:	vpcompressq %zmm1,%zmm1{%k1}{z}
 3c1b559:	popcnt %ecx,%ecx
 3c1b55d:	bzhi   %ecx,%r15d,%edx
 3c1b562:	movzbl %cl,%ecx
 3c1b565:	dec    %rcx
 3c1b568:	shr    $1,%edx
 3c1b56a:	vmovq  %xmm0,%r8
 3c1b56f:	vpermq %zmm0,%zmm2,%zmm2
 3c1b575:	vmovq  %rcx,%xmm0
 3c1b57a:	vpcmpleuq %zmm2,%zmm1,%k0
 3c1b581:	vpermq %zmm1,%zmm0,%zmm0
 3c1b587:	kmovd  %k0,%esi
 3c1b58b:	vmovq  %xmm0,%rcx
 3c1b590:	and    %dl,%sil
 3c1b593:	cmp    %r11,%r8
 3c1b596:	cmovb  %rbx,%rcx
 3c1b59a:	cmp    %dl,%sil
 3c1b59d:	cmovne %rbx,%rcx
 3c1b5a1:	cmp    $0xffffffffffffffff,%r11
 3c1b5a5:	cmove  %r11,%rcx
 3c1b5a9:	test   %dil,%dil
 3c1b5ac:	cmove  %r10,%r8
 3c1b5b0:	cmove  %r11,%rcx
 3c1b5b4:	cmp    $0xffffffffffffffff,%r10
 3c1b5b8:	cmovne %r10,%r8
 3c1b5bc:	test   %al,%al
 3c1b5be:	setne  %al
 3c1b5c1:	mov    %r8,(%r9)
 3c1b5c4:	mov    %rcx,0x8(%r9)
 3c1b5c8:	or     %al,0x10(%r9)
 3c1b5cc:	jmp    3c1b519 <foreign_debug_check_mixed_batch+0x2d9>
 3c1b5d1:	mov    0x20(%rsi),%r14
 3c1b5d5:	cmp    $0xff,%r11b
 3c1b5d9:	je     3c1b5e6 <foreign_debug_check_mixed_batch+0x3a6>
 3c1b5db:	test   $0x1,%r11b
 3c1b5df:	jne    3c1b655 <foreign_debug_check_mixed_batch+0x415>
 3c1b5e1:	xor    %r10d,%r10d
 3c1b5e4:	jmp    3c1b65d <foreign_debug_check_mixed_batch+0x41d>
 3c1b5e6:	mov    $0x410,%bp
 3c1b5ea:	vmovdqa -0x37b9f72(%rip),%ymm7        # 461680 <foreign_order_sort.masks8+0xfc0>
 3c1b5f2:	vmovdqa -0x37b9f9a(%rip),%ymm3        # 461660 <foreign_order_sort.masks8+0xfa0>
 3c1b5fa:	kmovd  %ebp,%k6
 3c1b5fe:	mov    $0x4104,%bp
 3c1b602:	vmovdqu32 0x8c(%rdx),%zmm4{%k6}{z}
 3c1b60c:	kmovd  %ebp,%k6
 3c1b610:	mov    $0x1041,%bp
 3c1b614:	vmovdqu32 0x4c(%rdx),%zmm5{%k6}{z}
 3c1b61e:	kmovd  %ebp,%k6
 3c1b622:	mov    $0x1,%bpl
 3c1b625:	vmovdqu32 0xc(%rdx),%zmm6{%k6}{z}
 3c1b62f:	kxnorb %k0,%k0,%k6
 3c1b633:	vpermi2d %zmm5,%zmm6,%zmm7
 3c1b639:	vpermt2d %zmm4,%zmm3,%zmm7
 3c1b63f:	vpxor  %xmm3,%xmm3,%xmm3
 3c1b643:	vpmovzxdq %ymm7,%zmm4
 3c1b649:	vpgatherqq (%r14,%zmm4,8),%zmm3{%k6}
 3c1b650:	jmp    3c1b388 <foreign_debug_check_mixed_batch+0x148>
 3c1b655:	mov    0xc(%rdx),%r15d
 3c1b659:	mov    (%r14,%r15,8),%r10
 3c1b65d:	test   $0x2,%r11b
 3c1b661:	jne    3c1b66e <foreign_debug_check_mixed_batch+0x42e>
 3c1b663:	movq   $0x0,0x10(%rsp)
 3c1b66c:	jmp    3c1b67b <foreign_debug_check_mixed_batch+0x43b>
 3c1b66e:	mov    0x24(%rdx),%r15d
 3c1b672:	mov    (%r14,%r15,8),%r15
 3c1b676:	mov    %r15,0x10(%rsp)
 3c1b67b:	test   $0x4,%r11b
 3c1b67f:	jne    3c1b68c <foreign_debug_check_mixed_batch+0x44c>
 3c1b681:	movq   $0x0,0x8(%rsp)
 3c1b68a:	jmp    3c1b699 <foreign_debug_check_mixed_batch+0x459>
 3c1b68c:	mov    0x3c(%rdx),%r15d
 3c1b690:	mov    (%r14,%r15,8),%r15
 3c1b694:	mov    %r15,0x8(%rsp)
 3c1b699:	test   $0x8,%r11b
 3c1b69d:	jne    3c1b6a3 <foreign_debug_check_mixed_batch+0x463>
 3c1b69f:	xor    %ebp,%ebp
 3c1b6a1:	jmp    3c1b6ab <foreign_debug_check_mixed_batch+0x46b>
 3c1b6a3:	mov    0x54(%rdx),%r15d
 3c1b6a7:	mov    (%r14,%r15,8),%rbp
 3c1b6ab:	test   $0x10,%r11b
 3c1b6af:	jne    3c1b6b6 <foreign_debug_check_mixed_batch+0x476>
 3c1b6b1:	xor    %r15d,%r15d
 3c1b6b4:	jmp    3c1b6be <foreign_debug_check_mixed_batch+0x47e>
 3c1b6b6:	mov    0x6c(%rdx),%r15d
 3c1b6ba:	mov    (%r14,%r15,8),%r15
 3c1b6be:	test   $0x20,%r11b
 3c1b6c2:	jne    3c1b6c9 <foreign_debug_check_mixed_batch+0x489>
 3c1b6c4:	xor    %r12d,%r12d
 3c1b6c7:	jmp    3c1b6d4 <foreign_debug_check_mixed_batch+0x494>
 3c1b6c9:	mov    0x84(%rdx),%r12d
 3c1b6d0:	mov    (%r14,%r12,8),%r12
 3c1b6d4:	test   $0x40,%r11b
 3c1b6d8:	jne    3c1b6df <foreign_debug_check_mixed_batch+0x49f>
 3c1b6da:	xor    %r13d,%r13d
 3c1b6dd:	jmp    3c1b6ea <foreign_debug_check_mixed_batch+0x4aa>
 3c1b6df:	mov    0x9c(%rdx),%r13d
 3c1b6e6:	mov    (%r14,%r13,8),%r13
 3c1b6ea:	test   %r11b,%r11b
 3c1b6ed:	js     3c1b6f3 <foreign_debug_check_mixed_batch+0x4b3>
 3c1b6ef:	xor    %edx,%edx
 3c1b6f1:	jmp    3c1b6fd <foreign_debug_check_mixed_batch+0x4bd>
 3c1b6f3:	mov    0xb4(%rdx),%edx
 3c1b6f9:	mov    (%r14,%rdx,8),%rdx
 3c1b6fd:	vmovq  %rdx,%xmm3
 3c1b702:	vmovq  %r13,%xmm4
 3c1b707:	vmovq  %r15,%xmm5
 3c1b70c:	vmovq  %r10,%xmm6
 3c1b711:	mov    $0xff,%r15d
 3c1b717:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c1b71b:	vmovq  %r12,%xmm4
 3c1b720:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1b724:	vmovq  0x8(%rsp),%xmm5
 3c1b72a:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c1b730:	vmovq  %rbp,%xmm4
 3c1b735:	mov    $0x1,%bpl
 3c1b738:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c1b73c:	vmovq  0x10(%rsp),%xmm5
 3c1b742:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c1b746:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c1b74c:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c1b753:	jmp    3c1b388 <foreign_debug_check_mixed_batch+0x148>
 3c1b758:	int3
 3c1b759:	int3
 3c1b75a:	int3
 3c1b75b:	int3
 3c1b75c:	int3
 3c1b75d:	int3
 3c1b75e:	int3
 3c1b75f:	int3
