0000000003c9622d <foreign_debug_check_skipping_batch>:
 3c9622d:	push   %rbp
 3c9622e:	push   %r15
 3c96230:	push   %r14
 3c96232:	push   %r13
 3c96234:	push   %r12
 3c96236:	push   %rbx
 3c96237:	sub    $0x1b8,%rsp
 3c9623e:	vpbroadcastq -0x384fb88(%rip),%zmm3        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c96248:	mov    $0xff,%eax
 3c9624d:	vmovdqa64 %zmm0,%zmm5
 3c96253:	vpbroadcastq -0x384fb75(%rip),%zmm7        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c9625d:	mov    %rcx,%r8
 3c96260:	mov    %rsi,%r11
 3c96263:	vpxor  %xmm6,%xmm6,%xmm6
 3c96267:	bzhi   %edx,%eax,%ebp
 3c9626c:	mov    $0xaaaa,%ax
 3c96270:	kmovd  %eax,%k0
 3c96274:	kmovd  %ebp,%k5
 3c96278:	knotw  %k0,%k1
 3c9627c:	vmovdqa32 %zmm1,%zmm0{%k1}{z}
 3c96282:	vpsllvq %zmm0,%zmm3,%zmm8
 3c96288:	vpsrlq $0x20,%zmm1,%zmm0
 3c9628f:	vptestmq -0x384fbc9(%rip){1to8},%zmm8,%k6{%k5}        # 4466d0 <foreign_debug_test_merge.lane_counts+0x10f0>
 3c96299:	vptestmq -0x384fbdb(%rip){1to8},%zmm8,%k0{%k5}        # 4466c8 <foreign_debug_test_merge.lane_counts+0x10e8>
 3c962a3:	vptestmq -0x384fbd5(%rip){1to8},%zmm8,%k1{%k5}        # 4466d8 <foreign_debug_test_merge.lane_counts+0x10f8>
 3c962ad:	vptestmq %zmm0,%zmm0,%k7{%k5}
 3c962b3:	vpsllq $0x3f,%zmm8,%zmm1
 3c962ba:	kmovd  %k7,%r13d
 3c962be:	vpbroadcastq -0x384fbd8(%rip),%zmm7{%k6}        # 4466f0 <foreign_debug_test_merge.lane_counts+0x1110>
 3c962c8:	kmovd  %k0,%eax
 3c962cc:	vpmovq2m %zmm1,%k0
 3c962d2:	kmovd  %k1,%ebx
 3c962d6:	kandb  %k5,%k0,%k4
 3c962da:	kmovb  %k4,%ecx
 3c962de:	andn   %ebp,%ecx,%r12d
 3c962e3:	cmp    %bpl,%al
 3c962e6:	jne    3c96375 <foreign_debug_check_skipping_batch+0x148>
 3c962ec:	vpbroadcastq 0x10(%rdi),%zmm1
 3c962f3:	vpsubq %zmm5,%zmm1,%zmm3
 3c962f9:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c96300:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c96307:	korb   %k0,%k1,%k0
 3c9630b:	kandb  %k5,%k0,%k0
 3c9630f:	kmovd  %k0,%eax
 3c96313:	cmp    %bpl,%al
 3c96316:	jne    3c96375 <foreign_debug_check_skipping_batch+0x148>
 3c96318:	mov    (%rdi),%rax
 3c9631b:	mov    0x80(%rax),%eax
 3c96321:	vpbroadcastq %rax,%zmm1
 3c96327:	vpcmpgtq %zmm0,%zmm1,%k0{%k5}
 3c9632d:	kmovd  %k0,%eax
 3c96331:	cmp    %bpl,%al
 3c96334:	sete   %al
 3c96337:	jne    3c96377 <foreign_debug_check_skipping_batch+0x14a>
 3c96339:	test   %r13b,%r13b
 3c9633c:	je     3c96377 <foreign_debug_check_skipping_batch+0x14a>
 3c9633e:	cmp    $0xff,%r13b
 3c96342:	jne    3c96561 <foreign_debug_check_skipping_batch+0x334>
 3c96348:	vpbroadcastq %xmm0,%zmm1
 3c9634e:	vpcmpneqq %zmm1,%zmm0,%k0
 3c96355:	kmovd  %k0,%eax
 3c96359:	test   %al,%al
 3c9635b:	jne    3c96561 <foreign_debug_check_skipping_batch+0x334>
 3c96361:	mov    0xc(%r11),%eax
 3c96365:	mov    0x20(%rdi),%rcx
 3c96369:	vpbroadcastq (%rcx,%rax,8),%zmm6
 3c96370:	jmp    3c965df <foreign_debug_check_skipping_batch+0x3b2>
 3c96375:	xor    %eax,%eax
 3c96377:	mov    %r12d,%ecx
 3c9637a:	vpsrlq $0x3d,%zmm6,%zmm9
 3c96381:	and    %r13b,%cl
 3c96384:	kmovd  %ecx,%k2
 3c96388:	test   %al,%al
 3c9638a:	je     3c96447 <foreign_debug_check_skipping_batch+0x21a>
 3c96390:	vpcmpeqq -0x384fc9a(%rip){1to8},%zmm9,%k1{%k2}        # 446700 <foreign_debug_test_merge.lane_counts+0x1120>
 3c9639a:	kmovd  %k1,%r15d
 3c9639e:	test   %r15b,%r15b
 3c963a1:	je     3c96447 <foreign_debug_check_skipping_batch+0x21a>
 3c963a7:	vpsrlq $0x20,%zmm6,%zmm0
 3c963ae:	vpandq -0x384fca8(%rip){1to8},%zmm0,%zmm0        # 446710 <foreign_debug_test_merge.lane_counts+0x1130>
 3c963b8:	mov    $0xaaaa,%ax
 3c963bc:	kmovw  %k2,0x16(%rsp)
 3c963c2:	vptestmq -0x384fcc4(%rip){1to8},%zmm6,%k2{%k1}        # 446708 <foreign_debug_test_merge.lane_counts+0x1128>
 3c963cc:	mov    0x30(%rdi),%rcx
 3c963d0:	kmovd  %eax,%k0
 3c963d4:	movzbl %r15b,%eax
 3c963d8:	tzcnt  %eax,%eax
 3c963dc:	knotw  %k0,%k3
 3c963e0:	vpbroadcastq %rax,%zmm3
 3c963e6:	vmovdqa32 %zmm6,%zmm4{%k3}{z}
 3c963ec:	vpaddq %zmm2,%zmm4,%zmm1
 3c963f2:	vpermq %zmm0,%zmm3,%zmm3
 3c963f8:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c963fe:	vmovq  %xmm3,%rax
 3c96403:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c96409:	lea    (%rax,%rax,4),%rax
 3c9640d:	shl    $0x4,%rax
 3c96411:	vpcmpleuq 0x10(%rcx,%rax,1){1to8},%zmm1,%k0{%k1}
 3c9641a:	kmovd  %k0,%r14d
 3c9641e:	knotb  %k1,%k0
 3c96422:	kmovd  %k0,%eax
 3c96426:	and    %r15b,%al
 3c96429:	jne    3c96717 <foreign_debug_check_skipping_batch+0x4ea>
 3c9642f:	kmovw  0x16(%rsp),%k2
 3c96435:	xor    %eax,%eax
 3c96437:	cmp    %r15b,%r14b
 3c9643a:	jne    3c964c6 <foreign_debug_check_skipping_batch+0x299>
 3c96440:	and    %bl,%r15b
 3c96443:	je     3c9644b <foreign_debug_check_skipping_batch+0x21e>
 3c96445:	jmp    3c964c6 <foreign_debug_check_skipping_batch+0x299>
 3c96447:	test   %al,%al
 3c96449:	je     3c964c4 <foreign_debug_check_skipping_batch+0x297>
 3c9644b:	vpcmpeqq -0x384fd95(%rip){1to8},%zmm9,%k1{%k2}        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c96455:	vpcmpeqq -0x384fd77(%rip){1to8},%zmm9,%k0{%k7}        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c9645f:	kmovd  %k1,%ecx
 3c96463:	kmovd  %k0,%eax
 3c96467:	and    %cl,%bl
 3c96469:	or     %al,%bl
 3c9646b:	jne    3c964c4 <foreign_debug_check_skipping_batch+0x297>
 3c9646d:	vpandq -0x384fd7f(%rip){1to8},%zmm6,%zmm0        # 4466f8 <foreign_debug_test_merge.lane_counts+0x1118>
 3c96477:	vptestmq -0x384fda1(%rip){1to8},%zmm8,%k2{%k5}        # 4466e0 <foreign_debug_test_merge.lane_counts+0x1100>
 3c96481:	not    %r13b
 3c96484:	kmovd  %k6,%eax
 3c96488:	kmovd  %r13d,%k3
 3c9648d:	or     %cl,%r13b
 3c96490:	mov    %eax,%ecx
 3c96492:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c96498:	not    %cl
 3c9649a:	and    %r12b,%cl
 3c9649d:	and    %r13b,%cl
 3c964a0:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c964a6:	vpaddq -0x384fd98(%rip){1to8},%zmm1,%zmm1{%k2}        # 446718 <foreign_debug_test_merge.lane_counts+0x1138>
 3c964b0:	vpcmpnleuq -0x384fd9b(%rip){1to8},%zmm1,%k0        # 446720 <foreign_debug_test_merge.lane_counts+0x1140>
 3c964bb:	kmovd  %k0,%esi
 3c964bf:	test   %cl,%sil
 3c964c2:	je     3c964db <foreign_debug_check_skipping_batch+0x2ae>
 3c964c4:	xor    %eax,%eax
 3c964c6:	add    $0x1b8,%rsp
 3c964cd:	pop    %rbx
 3c964ce:	pop    %r12
 3c964d0:	pop    %r13
 3c964d2:	pop    %r14
 3c964d4:	pop    %r15
 3c964d6:	pop    %rbp
 3c964d7:	vzeroupper
 3c964da:	ret
 3c964db:	vpaddq %zmm5,%zmm7,%zmm1
 3c964e1:	kmovd  %k4,%ecx
 3c964e5:	test   %cl,%cl
 3c964e7:	jne    3c96700 <foreign_debug_check_skipping_batch+0x4d3>
 3c964ed:	vpmovsxbq -0x384fdcf(%rip),%zmm0        # 446728 <foreign_debug_test_merge.lane_counts+0x1148>
 3c964f7:	dec    %edx
 3c964f9:	shr    $1,%ebp
 3c964fb:	mov    (%r11),%r9
 3c964fe:	lea    (%rdx,%rdx,2),%rsi
 3c96502:	mov    (%r11,%rsi,8),%rsi
 3c96506:	vpermq %zmm5,%zmm0,%zmm0
 3c9650c:	vpcmpleuq %zmm0,%zmm1,%k0
 3c96513:	kmovd  %k0,%ecx
 3c96517:	and    %bpl,%cl
 3c9651a:	cmpq   $0xffffffffffffffff,(%r8)
 3c9651e:	jne    3c96523 <foreign_debug_check_skipping_batch+0x2f6>
 3c96520:	mov    %r9,(%r8)
 3c96523:	movzbl %al,%eax
 3c96526:	xor    %edi,%edi
 3c96528:	movzbl %cl,%ecx
 3c9652b:	bt     %edx,%eax
 3c9652e:	mov    $0xffffffffffffffff,%rdx
 3c96535:	setb   %dil
 3c96539:	lea    0x4(%rsi,%rdi,4),%rax
 3c9653e:	mov    0x8(%r8),%rdi
 3c96542:	cmp    %rdi,%r9
 3c96545:	cmovb  %rdx,%rax
 3c96549:	cmp    %ecx,%ebp
 3c9654b:	cmovne %rdx,%rax
 3c9654f:	cmp    %rdx,%rdi
 3c96552:	cmove  %rdi,%rax
 3c96556:	mov    %rax,0x8(%r8)
 3c9655a:	mov    $0x1,%al
 3c9655c:	jmp    3c964c6 <foreign_debug_check_skipping_batch+0x299>
 3c96561:	mov    0x20(%rdi),%rax
 3c96565:	cmp    $0xff,%r13b
 3c96569:	je     3c96576 <foreign_debug_check_skipping_batch+0x349>
 3c9656b:	test   $0x1,%r13b
 3c9656f:	jne    3c965e6 <foreign_debug_check_skipping_batch+0x3b9>
 3c96571:	xor    %r14d,%r14d
 3c96574:	jmp    3c965ee <foreign_debug_check_skipping_batch+0x3c1>
 3c96576:	mov    $0x410,%cx
 3c9657a:	vpmovsxbd -0x384fe53(%rip),%ymm4        # 446730 <foreign_debug_test_merge.lane_counts+0x1150>
 3c96583:	vpmovsxbd -0x384fe54(%rip),%ymm0        # 446738 <foreign_debug_test_merge.lane_counts+0x1158>
 3c9658c:	kmovd  %ecx,%k1
 3c96590:	mov    $0x4104,%cx
 3c96594:	vmovdqu32 0x8c(%r11),%zmm1{%k1}{z}
 3c9659e:	kmovd  %ecx,%k1
 3c965a2:	mov    $0x1041,%cx
 3c965a6:	vmovdqu32 0x4c(%r11),%zmm6{%k1}{z}
 3c965b0:	kmovd  %ecx,%k1
 3c965b4:	vmovdqu32 0xc(%r11),%zmm3{%k1}{z}
 3c965be:	kxnorb %k0,%k0,%k1
 3c965c2:	vpermi2d %zmm6,%zmm3,%zmm4
 3c965c8:	vpxor  %xmm6,%xmm6,%xmm6
 3c965cc:	vpermt2d %zmm1,%zmm0,%zmm4
 3c965d2:	vpmovzxdq %ymm4,%zmm0
 3c965d8:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c965df:	mov    $0x1,%al
 3c965e1:	jmp    3c96377 <foreign_debug_check_skipping_batch+0x14a>
 3c965e6:	mov    0xc(%r11),%ecx
 3c965ea:	mov    (%rax,%rcx,8),%r14
 3c965ee:	test   $0x2,%r13b
 3c965f2:	jne    3c965f9 <foreign_debug_check_skipping_batch+0x3cc>
 3c965f4:	xor    %r15d,%r15d
 3c965f7:	jmp    3c96601 <foreign_debug_check_skipping_batch+0x3d4>
 3c965f9:	mov    0x24(%r11),%ecx
 3c965fd:	mov    (%rax,%rcx,8),%r15
 3c96601:	test   $0x4,%r13b
 3c96605:	jne    3c9660b <foreign_debug_check_skipping_batch+0x3de>
 3c96607:	xor    %esi,%esi
 3c96609:	jmp    3c96613 <foreign_debug_check_skipping_batch+0x3e6>
 3c9660b:	mov    0x3c(%r11),%esi
 3c9660f:	mov    (%rax,%rsi,8),%rsi
 3c96613:	mov    %r8,0x20(%rsp)
 3c96618:	test   $0x8,%r13b
 3c9661c:	jne    3c96623 <foreign_debug_check_skipping_batch+0x3f6>
 3c9661e:	xor    %r8d,%r8d
 3c96621:	jmp    3c9662b <foreign_debug_check_skipping_batch+0x3fe>
 3c96623:	mov    0x54(%r11),%r8d
 3c96627:	mov    (%rax,%r8,8),%r8
 3c9662b:	mov    %rdx,0x18(%rsp)
 3c96630:	test   $0x10,%r13b
 3c96634:	jne    3c9663b <foreign_debug_check_skipping_batch+0x40e>
 3c96636:	xor    %r9d,%r9d
 3c96639:	jmp    3c96643 <foreign_debug_check_skipping_batch+0x416>
 3c9663b:	mov    0x6c(%r11),%r9d
 3c9663f:	mov    (%rax,%r9,8),%r9
 3c96643:	test   $0x20,%r13b
 3c96647:	jne    3c9664e <foreign_debug_check_skipping_batch+0x421>
 3c96649:	xor    %r10d,%r10d
 3c9664c:	jmp    3c96659 <foreign_debug_check_skipping_batch+0x42c>
 3c9664e:	mov    0x84(%r11),%r10d
 3c96655:	mov    (%rax,%r10,8),%r10
 3c96659:	test   $0x40,%r13b
 3c9665d:	jne    3c96667 <foreign_debug_check_skipping_batch+0x43a>
 3c9665f:	mov    %r11,%rcx
 3c96662:	xor    %r11d,%r11d
 3c96665:	jmp    3c96675 <foreign_debug_check_skipping_batch+0x448>
 3c96667:	mov    %r11,%rcx
 3c9666a:	mov    0x9c(%r11),%r11d
 3c96671:	mov    (%rax,%r11,8),%r11
 3c96675:	test   %r13b,%r13b
 3c96678:	js     3c9667e <foreign_debug_check_skipping_batch+0x451>
 3c9667a:	xor    %eax,%eax
 3c9667c:	jmp    3c966a1 <foreign_debug_check_skipping_batch+0x474>
 3c9667e:	mov    %r8,%rdx
 3c96681:	mov    %rsi,%r8
 3c96684:	mov    %r15,%rsi
 3c96687:	mov    %r14,%r15
 3c9668a:	mov    0xb4(%rcx),%r14d
 3c96691:	mov    (%rax,%r14,8),%rax
 3c96695:	mov    %r15,%r14
 3c96698:	mov    %rsi,%r15
 3c9669b:	mov    %r8,%rsi
 3c9669e:	mov    %rdx,%r8
 3c966a1:	vmovq  %rax,%xmm0
 3c966a6:	vmovq  %r11,%xmm1
 3c966ab:	vmovq  %r9,%xmm3
 3c966b0:	mov    0x18(%rsp),%rdx
 3c966b5:	vmovq  %r15,%xmm4
 3c966ba:	mov    $0x1,%al
 3c966bc:	mov    %rcx,%r11
 3c966bf:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c966c3:	vmovq  %r10,%xmm1
 3c966c8:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c966cc:	vmovq  %rsi,%xmm3
 3c966d1:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c966d7:	vmovq  %r8,%xmm1
 3c966dc:	mov    0x20(%rsp),%r8
 3c966e1:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c966e5:	vmovq  %r14,%xmm3
 3c966ea:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c966ee:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c966f4:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c966fb:	jmp    3c96377 <foreign_debug_check_skipping_batch+0x14a>
 3c96700:	movzbl %r12b,%esi
 3c96704:	mov    %r8,%rdi
 3c96707:	vmovdqa64 %zmm5,%zmm0
 3c9670d:	call   3c967fc <foreign_debug_checked_fields>
 3c96712:	jmp    3c9655a <foreign_debug_check_skipping_batch+0x32d>
 3c96717:	movzbl %al,%esi
 3c9671a:	mov    %r8,0x20(%rsp)
 3c9671f:	mov    %rdx,0x18(%rsp)
 3c96724:	mov    %r11,0x28(%rsp)
 3c96729:	vmovdqu64 %zmm5,0x170(%rsp)
 3c96734:	vmovdqu64 %zmm2,0x130(%rsp)
 3c9673f:	kmovw  %k4,0x14(%rsp)
 3c96745:	vmovdqu64 %zmm7,0xf0(%rsp)
 3c96750:	vmovdqu64 %zmm8,0xb0(%rsp)
 3c9675b:	kmovw  %k5,0x12(%rsp)
 3c96761:	kmovw  %k6,0x10(%rsp)
 3c96767:	kmovw  %k7,0xe(%rsp)
 3c9676d:	vmovdqu64 %zmm6,0x70(%rsp)
 3c96778:	vmovdqu64 %zmm9,0x30(%rsp)
 3c96783:	call   3c961cf <foreign_debug_strings_further>
 3c96788:	vmovdqu64 0x30(%rsp),%zmm9
 3c96793:	vmovdqu64 0x70(%rsp),%zmm6
 3c9679e:	vmovdqu64 0xb0(%rsp),%zmm8
 3c967a9:	vmovdqu64 0xf0(%rsp),%zmm7
 3c967b4:	vmovdqu64 0x130(%rsp),%zmm2
 3c967bf:	vmovdqu64 0x170(%rsp),%zmm5
 3c967ca:	kmovw  0xe(%rsp),%k7
 3c967d0:	kmovw  0x10(%rsp),%k6
 3c967d6:	kmovw  0x12(%rsp),%k5
 3c967dc:	kmovw  0x14(%rsp),%k4
 3c967e2:	mov    0x28(%rsp),%r11
 3c967e7:	mov    0x18(%rsp),%rdx
 3c967ec:	mov    0x20(%rsp),%r8
 3c967f1:	or     %r14b,%al
 3c967f4:	mov    %eax,%r14d
 3c967f7:	jmp    3c9642f <foreign_debug_check_skipping_batch+0x202>
