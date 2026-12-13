0000000003c96201 <foreign_debug_check_skipping_batch>:
 3c96201:	push   %rbp
 3c96202:	push   %r15
 3c96204:	push   %r14
 3c96206:	push   %r13
 3c96208:	push   %r12
 3c9620a:	push   %rbx
 3c9620b:	sub    $0x1f8,%rsp
 3c96212:	vpbroadcastq -0x384fb5c(%rip),%zmm3        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c9621c:	mov    $0xff,%eax
 3c96221:	vmovdqa64 %zmm0,%zmm5
 3c96227:	vpxor  %xmm0,%xmm0,%xmm0
 3c9622b:	vmovdqu %ymm0,0x10(%rdi)
 3c96230:	vmovdqu %ymm0,(%rdi)
 3c96234:	vpbroadcastq -0x384fb56(%rip),%zmm7        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c9623e:	mov    %rdi,%r12
 3c96241:	mov    %rsi,%r10
 3c96244:	mov    %rcx,%r11
 3c96247:	vpxor  %xmm6,%xmm6,%xmm6
 3c9624b:	bzhi   %r8d,%eax,%r15d
 3c96250:	mov    $0xaaaa,%ax
 3c96254:	kmovd  %eax,%k0
 3c96258:	kmovd  %r15d,%k4
 3c9625d:	knotw  %k0,%k1
 3c96261:	vmovdqa32 %zmm1,%zmm0{%k1}{z}
 3c96267:	vpsllvq %zmm0,%zmm3,%zmm8
 3c9626d:	vpsrlq $0x20,%zmm1,%zmm0
 3c96274:	vptestmq -0x384fbb6(%rip){1to8},%zmm8,%k0{%k4}        # 4466c8 <foreign_debug_test_merge.lane_counts+0x10e8>
 3c9627e:	vptestmq -0x384fbb8(%rip){1to8},%zmm8,%k5{%k4}        # 4466d0 <foreign_debug_test_merge.lane_counts+0x10f0>
 3c96288:	vpsllq $0x3f,%zmm8,%zmm1
 3c9628f:	vptestmq %zmm0,%zmm0,%k6{%k4}
 3c96295:	kmovd  %k6,%ebx
 3c96299:	kmovd  %k0,%eax
 3c9629d:	vpmovq2m %zmm1,%k0
 3c962a3:	vpbroadcastq -0x384fbbd(%rip),%zmm7{%k5}        # 4466f0 <foreign_debug_test_merge.lane_counts+0x1110>
 3c962ad:	kandb  %k4,%k0,%k1
 3c962b1:	kmovd  %k1,%edi
 3c962b5:	vptestmq -0x384fbe7(%rip){1to8},%zmm8,%k1{%k4}        # 4466d8 <foreign_debug_test_merge.lane_counts+0x10f8>
 3c962bf:	andn   %r15d,%edi,%esi
 3c962c4:	kmovd  %k1,%r13d
 3c962c8:	cmp    %r15b,%al
 3c962cb:	jne    3c96357 <foreign_debug_check_skipping_batch+0x156>
 3c962d1:	vpbroadcastq 0x10(%r10),%zmm1
 3c962d8:	vpsubq %zmm5,%zmm1,%zmm3
 3c962de:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c962e5:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c962ec:	korb   %k0,%k1,%k0
 3c962f0:	kandb  %k4,%k0,%k0
 3c962f4:	kmovd  %k0,%eax
 3c962f8:	cmp    %r15b,%al
 3c962fb:	jne    3c96357 <foreign_debug_check_skipping_batch+0x156>
 3c962fd:	mov    (%r10),%rax
 3c96300:	mov    0x80(%rax),%eax
 3c96306:	vpbroadcastq %rax,%zmm1
 3c9630c:	vpcmpgtq %zmm0,%zmm1,%k0{%k4}
 3c96312:	kmovd  %k0,%eax
 3c96316:	cmp    %r15b,%al
 3c96319:	sete   %al
 3c9631c:	jne    3c96359 <foreign_debug_check_skipping_batch+0x158>
 3c9631e:	test   %bl,%bl
 3c96320:	je     3c96359 <foreign_debug_check_skipping_batch+0x158>
 3c96322:	cmp    $0xff,%bl
 3c96325:	jne    3c9656a <foreign_debug_check_skipping_batch+0x369>
 3c9632b:	vpbroadcastq %xmm0,%zmm1
 3c96331:	vpcmpneqq %zmm1,%zmm0,%k0
 3c96338:	kmovd  %k0,%eax
 3c9633c:	test   %al,%al
 3c9633e:	jne    3c9656a <foreign_debug_check_skipping_batch+0x369>
 3c96344:	mov    0xc(%rdx),%eax
 3c96347:	mov    0x20(%r10),%rcx
 3c9634b:	vpbroadcastq (%rcx,%rax,8),%zmm6
 3c96352:	jmp    3c965e5 <foreign_debug_check_skipping_batch+0x3e4>
 3c96357:	xor    %eax,%eax
 3c96359:	mov    %esi,%ecx
 3c9635b:	vpsrlq $0x3d,%zmm6,%zmm9
 3c96362:	and    %bl,%cl
 3c96364:	kmovd  %ecx,%k7
 3c96368:	test   %al,%al
 3c9636a:	je     3c96419 <foreign_debug_check_skipping_batch+0x218>
 3c96370:	vpcmpeqq -0x384fc7a(%rip){1to8},%zmm9,%k1{%k7}        # 446700 <foreign_debug_test_merge.lane_counts+0x1120>
 3c9637a:	kmovd  %k1,%r14d
 3c9637e:	test   %r14b,%r14b
 3c96381:	je     3c96419 <foreign_debug_check_skipping_batch+0x218>
 3c96387:	vpsrlq $0x20,%zmm6,%zmm0
 3c9638e:	vpandq -0x384fc88(%rip){1to8},%zmm0,%zmm0        # 446710 <foreign_debug_test_merge.lane_counts+0x1130>
 3c96398:	mov    $0xaaaa,%ax
 3c9639c:	vptestmq -0x384fc9e(%rip){1to8},%zmm6,%k2{%k1}        # 446708 <foreign_debug_test_merge.lane_counts+0x1128>
 3c963a6:	mov    0x30(%r10),%rcx
 3c963aa:	kmovd  %eax,%k0
 3c963ae:	movzbl %r14b,%eax
 3c963b2:	tzcnt  %eax,%eax
 3c963b6:	knotw  %k0,%k3
 3c963ba:	vpbroadcastq %rax,%zmm3
 3c963c0:	vmovdqa32 %zmm6,%zmm4{%k3}{z}
 3c963c6:	vpaddq %zmm2,%zmm4,%zmm1
 3c963cc:	vpermq %zmm0,%zmm3,%zmm3
 3c963d2:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c963d8:	vmovq  %xmm3,%rax
 3c963dd:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c963e3:	lea    (%rax,%rax,4),%rax
 3c963e7:	shl    $0x4,%rax
 3c963eb:	vpcmpleuq 0x10(%rcx,%rax,1){1to8},%zmm1,%k0{%k1}
 3c963f4:	kmovd  %k0,%ebp
 3c963f8:	knotb  %k1,%k0
 3c963fc:	kmovd  %k0,%eax
 3c96400:	and    %r14b,%al
 3c96403:	jne    3c96730 <foreign_debug_check_skipping_batch+0x52f>
 3c96409:	cmp    %r14b,%bpl
 3c9640c:	jne    3c96496 <foreign_debug_check_skipping_batch+0x295>
 3c96412:	and    %r13b,%r14b
 3c96415:	je     3c9641d <foreign_debug_check_skipping_batch+0x21c>
 3c96417:	jmp    3c96496 <foreign_debug_check_skipping_batch+0x295>
 3c96419:	test   %al,%al
 3c9641b:	je     3c96496 <foreign_debug_check_skipping_batch+0x295>
 3c9641d:	vpcmpeqq -0x384fd67(%rip){1to8},%zmm9,%k1{%k7}        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c96427:	vpcmpeqq -0x384fd49(%rip){1to8},%zmm9,%k0{%k6}        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c96431:	kmovd  %k1,%ecx
 3c96435:	kmovd  %k0,%eax
 3c96439:	and    %cl,%r13b
 3c9643c:	or     %al,%r13b
 3c9643f:	jne    3c96496 <foreign_debug_check_skipping_batch+0x295>
 3c96441:	vpandq -0x384fd53(%rip){1to8},%zmm6,%zmm0        # 4466f8 <foreign_debug_test_merge.lane_counts+0x1118>
 3c9644b:	vptestmq -0x384fd75(%rip){1to8},%zmm8,%k2{%k4}        # 4466e0 <foreign_debug_test_merge.lane_counts+0x1100>
 3c96455:	not    %bl
 3c96457:	kmovd  %k5,%eax
 3c9645b:	kmovd  %ebx,%k3
 3c9645f:	or     %cl,%bl
 3c96461:	mov    %eax,%ecx
 3c96463:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c96469:	not    %cl
 3c9646b:	and    %sil,%cl
 3c9646e:	and    %bl,%cl
 3c96470:	mov    %esi,%ebx
 3c96472:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c96478:	vpaddq -0x384fd6a(%rip){1to8},%zmm1,%zmm1{%k2}        # 446718 <foreign_debug_test_merge.lane_counts+0x1138>
 3c96482:	vpcmpnleuq -0x384fd6d(%rip){1to8},%zmm1,%k0        # 446720 <foreign_debug_test_merge.lane_counts+0x1140>
 3c9648d:	kmovd  %k0,%esi
 3c96491:	test   %cl,%sil
 3c96494:	je     3c964e5 <foreign_debug_check_skipping_batch+0x2e4>
 3c96496:	mov    %r8d,%ecx
 3c96499:	lea    0x1c8(%rsp),%r14
 3c964a1:	add    %r11,%rcx
 3c964a4:	mov    %r10,%rsi
 3c964a7:	mov    %r11,%rdx
 3c964aa:	mov    %r9,%r8
 3c964ad:	mov    %r14,%rdi
 3c964b0:	vzeroupper
 3c964b3:	call   3c951e0 <foreign_debug_check>
 3c964b8:	vmovdqu 0x10(%r14),%ymm1
 3c964be:	vmovdqu (%r14),%ymm0
 3c964c3:	vmovdqu %ymm1,0x10(%r12)
 3c964ca:	vmovdqu %ymm0,(%r12)
 3c964d0:	add    $0x1f8,%rsp
 3c964d7:	pop    %rbx
 3c964d8:	pop    %r12
 3c964da:	pop    %r13
 3c964dc:	pop    %r14
 3c964de:	pop    %r15
 3c964e0:	pop    %rbp
 3c964e1:	vzeroupper
 3c964e4:	ret
 3c964e5:	vpaddq %zmm5,%zmm7,%zmm1
 3c964eb:	test   %dil,%dil
 3c964ee:	jne    3c9670c <foreign_debug_check_skipping_batch+0x50b>
 3c964f4:	vpmovsxbq -0x384fdd6(%rip),%zmm0        # 446728 <foreign_debug_test_merge.lane_counts+0x1148>
 3c964fe:	dec    %r8d
 3c96501:	shr    $1,%r15d
 3c96504:	mov    (%rdx),%r10
 3c96507:	lea    (%r8,%r8,2),%rsi
 3c9650b:	mov    (%rdx,%rsi,8),%rsi
 3c9650f:	vpermq %zmm5,%zmm0,%zmm0
 3c96515:	vpcmpleuq %zmm0,%zmm1,%k0
 3c9651c:	kmovd  %k0,%ecx
 3c96520:	and    %r15b,%cl
 3c96523:	cmpq   $0xffffffffffffffff,(%r9)
 3c96527:	jne    3c9652c <foreign_debug_check_skipping_batch+0x32b>
 3c96529:	mov    %r10,(%r9)
 3c9652c:	movzbl %al,%eax
 3c9652f:	xor    %edi,%edi
 3c96531:	movzbl %cl,%ecx
 3c96534:	mov    $0xffffffffffffffff,%rdx
 3c9653b:	bt     %r8d,%eax
 3c9653f:	setb   %dil
 3c96543:	lea    0x4(%rsi,%rdi,4),%rax
 3c96548:	mov    0x8(%r9),%rdi
 3c9654c:	cmp    %rdi,%r10
 3c9654f:	cmovb  %rdx,%rax
 3c96553:	cmp    %ecx,%r15d
 3c96556:	cmovne %rdx,%rax
 3c9655a:	cmp    %rdx,%rdi
 3c9655d:	cmove  %rdi,%rax
 3c96561:	mov    %rax,0x8(%r9)
 3c96565:	jmp    3c964d0 <foreign_debug_check_skipping_batch+0x2cf>
 3c9656a:	mov    0x20(%r10),%rax
 3c9656e:	cmp    $0xff,%bl
 3c96571:	je     3c9657c <foreign_debug_check_skipping_batch+0x37b>
 3c96573:	test   $0x1,%bl
 3c96576:	jne    3c965ec <foreign_debug_check_skipping_batch+0x3eb>
 3c96578:	xor    %ecx,%ecx
 3c9657a:	jmp    3c965f3 <foreign_debug_check_skipping_batch+0x3f2>
 3c9657c:	mov    $0x410,%cx
 3c96580:	vpmovsxbd -0x384fe59(%rip),%ymm4        # 446730 <foreign_debug_test_merge.lane_counts+0x1150>
 3c96589:	vpmovsxbd -0x384fe5a(%rip),%ymm0        # 446738 <foreign_debug_test_merge.lane_counts+0x1158>
 3c96592:	kmovd  %ecx,%k1
 3c96596:	mov    $0x4104,%cx
 3c9659a:	vmovdqu32 0x8c(%rdx),%zmm1{%k1}{z}
 3c965a4:	kmovd  %ecx,%k1
 3c965a8:	mov    $0x1041,%cx
 3c965ac:	vmovdqu32 0x4c(%rdx),%zmm6{%k1}{z}
 3c965b6:	kmovd  %ecx,%k1
 3c965ba:	vmovdqu32 0xc(%rdx),%zmm3{%k1}{z}
 3c965c4:	kxnorb %k0,%k0,%k1
 3c965c8:	vpermi2d %zmm6,%zmm3,%zmm4
 3c965ce:	vpxor  %xmm6,%xmm6,%xmm6
 3c965d2:	vpermt2d %zmm1,%zmm0,%zmm4
 3c965d8:	vpmovzxdq %ymm4,%zmm0
 3c965de:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c965e5:	mov    $0x1,%al
 3c965e7:	jmp    3c96359 <foreign_debug_check_skipping_batch+0x158>
 3c965ec:	mov    0xc(%rdx),%ecx
 3c965ef:	mov    (%rax,%rcx,8),%rcx
 3c965f3:	test   $0x2,%bl
 3c965f6:	jne    3c96603 <foreign_debug_check_skipping_batch+0x402>
 3c965f8:	movq   $0x0,0x18(%rsp)
 3c96601:	jmp    3c96615 <foreign_debug_check_skipping_batch+0x414>
 3c96603:	mov    %rcx,%r14
 3c96606:	mov    0x24(%rdx),%ecx
 3c96609:	mov    (%rax,%rcx,8),%rcx
 3c9660d:	mov    %rcx,0x18(%rsp)
 3c96612:	mov    %r14,%rcx
 3c96615:	mov    %esi,0x8(%rsp)
 3c96619:	test   $0x4,%bl
 3c9661c:	jne    3c96622 <foreign_debug_check_skipping_batch+0x421>
 3c9661e:	xor    %esi,%esi
 3c96620:	jmp    3c96629 <foreign_debug_check_skipping_batch+0x428>
 3c96622:	mov    0x3c(%rdx),%esi
 3c96625:	mov    (%rax,%rsi,8),%rsi
 3c96629:	mov    %edi,0xc(%rsp)
 3c9662d:	test   $0x8,%bl
 3c96630:	jne    3c96636 <foreign_debug_check_skipping_batch+0x435>
 3c96632:	xor    %edi,%edi
 3c96634:	jmp    3c9663d <foreign_debug_check_skipping_batch+0x43c>
 3c96636:	mov    0x54(%rdx),%edi
 3c96639:	mov    (%rax,%rdi,8),%rdi
 3c9663d:	mov    %r10,0x28(%rsp)
 3c96642:	test   $0x10,%bl
 3c96645:	jne    3c9664b <foreign_debug_check_skipping_batch+0x44a>
 3c96647:	xor    %ebp,%ebp
 3c96649:	jmp    3c96653 <foreign_debug_check_skipping_batch+0x452>
 3c9664b:	mov    0x6c(%rdx),%r10d
 3c9664f:	mov    (%rax,%r10,8),%rbp
 3c96653:	test   $0x20,%bl
 3c96656:	jne    3c9665d <foreign_debug_check_skipping_batch+0x45c>
 3c96658:	xor    %r14d,%r14d
 3c9665b:	jmp    3c96668 <foreign_debug_check_skipping_batch+0x467>
 3c9665d:	mov    0x84(%rdx),%r10d
 3c96664:	mov    (%rax,%r10,8),%r14
 3c96668:	test   $0x40,%bl
 3c9666b:	jne    3c96672 <foreign_debug_check_skipping_batch+0x471>
 3c9666d:	xor    %r10d,%r10d
 3c96670:	jmp    3c9667d <foreign_debug_check_skipping_batch+0x47c>
 3c96672:	mov    0x9c(%rdx),%r10d
 3c96679:	mov    (%rax,%r10,8),%r10
 3c9667d:	test   %bl,%bl
 3c9667f:	js     3c96685 <foreign_debug_check_skipping_batch+0x484>
 3c96681:	xor    %eax,%eax
 3c96683:	jmp    3c966ac <foreign_debug_check_skipping_batch+0x4ab>
 3c96685:	mov    %rdi,0x20(%rsp)
 3c9668a:	mov    %rsi,%rdi
 3c9668d:	mov    %rcx,%rsi
 3c96690:	mov    %r11,%rcx
 3c96693:	mov    0xb4(%rdx),%r11d
 3c9669a:	mov    (%rax,%r11,8),%rax
 3c9669e:	mov    %rcx,%r11
 3c966a1:	mov    %rsi,%rcx
 3c966a4:	mov    %rdi,%rsi
 3c966a7:	mov    0x20(%rsp),%rdi
 3c966ac:	vmovq  0x18(%rsp),%xmm4
 3c966b2:	vmovq  %rax,%xmm0
 3c966b7:	vmovq  %r10,%xmm1
 3c966bc:	vmovq  %rbp,%xmm3
 3c966c1:	mov    0x28(%rsp),%r10
 3c966c6:	mov    $0x1,%al
 3c966c8:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c966cc:	vmovq  %r14,%xmm1
 3c966d1:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c966d5:	vmovq  %rsi,%xmm3
 3c966da:	mov    0x8(%rsp),%esi
 3c966de:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c966e4:	vmovq  %rdi,%xmm1
 3c966e9:	mov    0xc(%rsp),%edi
 3c966ed:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c966f1:	vmovq  %rcx,%xmm3
 3c966f6:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c966fa:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c96700:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c96707:	jmp    3c96359 <foreign_debug_check_skipping_batch+0x158>
 3c9670c:	mov    %ebx,%ecx
 3c9670e:	movzbl %cl,%esi
 3c96711:	mov    %r9,%rdi
 3c96714:	vmovdqa64 %zmm5,%zmm0
 3c9671a:	add    $0x1f8,%rsp
 3c96721:	pop    %rbx
 3c96722:	pop    %r12
 3c96724:	pop    %r13
 3c96726:	pop    %r14
 3c96728:	pop    %r15
 3c9672a:	pop    %rbp
 3c9672b:	jmp    3c96817 <foreign_debug_checked_fields>
 3c96730:	mov    %esi,0x8(%rsp)
 3c96734:	movzbl %al,%esi
 3c96737:	mov    %edi,0xc(%rsp)
 3c9673b:	mov    %r10,%rdi
 3c9673e:	mov    %r9,0x18(%rsp)
 3c96743:	mov    %r8,0x20(%rsp)
 3c96748:	mov    %rdx,0x38(%rsp)
 3c9674d:	vmovdqu64 %zmm5,0x180(%rsp)
 3c96755:	mov    %r11,0x30(%rsp)
 3c9675a:	mov    %r10,0x28(%rsp)
 3c9675f:	vmovdqu64 %zmm2,0x140(%rsp)
 3c96767:	vmovdqu64 %zmm7,0x100(%rsp)
 3c9676f:	vmovdqu64 %zmm8,0xc0(%rsp)
 3c96777:	kmovw  %k4,0x16(%rsp)
 3c9677d:	kmovw  %k5,0x14(%rsp)
 3c96783:	kmovw  %k6,0x12(%rsp)
 3c96789:	vmovdqu64 %zmm6,0x80(%rsp)
 3c96791:	vmovdqu64 %zmm9,0x40(%rsp)
 3c96799:	kmovw  %k7,0x10(%rsp)
 3c9679f:	call   3c961a3 <foreign_debug_strings_further>
 3c967a4:	vmovdqu64 0x40(%rsp),%zmm9
 3c967ac:	vmovdqu64 0x80(%rsp),%zmm6
 3c967b4:	vmovdqu64 0xc0(%rsp),%zmm8
 3c967bc:	vmovdqu64 0x100(%rsp),%zmm7
 3c967c4:	vmovdqu64 0x140(%rsp),%zmm2
 3c967cc:	vmovdqu64 0x180(%rsp),%zmm5
 3c967d4:	kmovw  0x10(%rsp),%k7
 3c967da:	kmovw  0x12(%rsp),%k6
 3c967e0:	kmovw  0x14(%rsp),%k5
 3c967e6:	kmovw  0x16(%rsp),%k4
 3c967ec:	mov    0x8(%rsp),%esi
 3c967f0:	mov    0xc(%rsp),%edi
 3c967f4:	mov    0x28(%rsp),%r10
 3c967f9:	mov    0x30(%rsp),%r11
 3c967fe:	mov    0x38(%rsp),%rdx
 3c96803:	mov    0x20(%rsp),%r8
 3c96808:	mov    0x18(%rsp),%r9
 3c9680d:	or     %bpl,%al
 3c96810:	mov    %eax,%ebp
 3c96812:	jmp    3c96409 <foreign_debug_check_skipping_batch+0x208>
