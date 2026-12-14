0000000003c961e5 <foreign_debug_check_skipping_batch>:
 3c961e5:	push   %rbp
 3c961e6:	push   %r15
 3c961e8:	push   %r14
 3c961ea:	push   %r13
 3c961ec:	push   %r12
 3c961ee:	push   %rbx
 3c961ef:	sub    $0x1b8,%rsp
 3c961f6:	vpbroadcastq -0x384fb40(%rip),%zmm3        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c96200:	mov    $0xff,%eax
 3c96205:	vmovdqa64 %zmm0,%zmm5
 3c9620b:	vpbroadcastq -0x384fb2d(%rip),%zmm7        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c96215:	mov    %rcx,%r8
 3c96218:	mov    %rsi,%r11
 3c9621b:	vpxor  %xmm6,%xmm6,%xmm6
 3c9621f:	bzhi   %edx,%eax,%ebp
 3c96224:	mov    $0xaaaa,%ax
 3c96228:	kmovd  %eax,%k0
 3c9622c:	kmovd  %ebp,%k4
 3c96230:	knotw  %k0,%k1
 3c96234:	vmovdqa32 %zmm1,%zmm0{%k1}{z}
 3c9623a:	vpsllvq %zmm0,%zmm3,%zmm8
 3c96240:	vpsrlq $0x20,%zmm1,%zmm0
 3c96247:	vptestmq -0x384fb89(%rip){1to8},%zmm8,%k0{%k4}        # 4466c8 <foreign_debug_test_merge.lane_counts+0x10e8>
 3c96251:	vptestmq -0x384fb8b(%rip){1to8},%zmm8,%k5{%k4}        # 4466d0 <foreign_debug_test_merge.lane_counts+0x10f0>
 3c9625b:	vpsllq $0x3f,%zmm8,%zmm1
 3c96262:	vptestmq %zmm0,%zmm0,%k6{%k4}
 3c96268:	kmovd  %k6,%ebx
 3c9626c:	kmovd  %k0,%eax
 3c96270:	vpmovq2m %zmm1,%k0
 3c96276:	vpbroadcastq -0x384fb90(%rip),%zmm7{%k5}        # 4466f0 <foreign_debug_test_merge.lane_counts+0x1110>
 3c96280:	kandb  %k4,%k0,%k1
 3c96284:	kmovd  %k1,%r9d
 3c96288:	vptestmq -0x384fbba(%rip){1to8},%zmm8,%k1{%k4}        # 4466d8 <foreign_debug_test_merge.lane_counts+0x10f8>
 3c96292:	andn   %ebp,%r9d,%r12d
 3c96297:	kmovd  %k1,%r15d
 3c9629b:	cmp    %bpl,%al
 3c9629e:	jne    3c9632b <foreign_debug_check_skipping_batch+0x146>
 3c962a4:	vpbroadcastq 0x10(%rdi),%zmm1
 3c962ab:	vpsubq %zmm5,%zmm1,%zmm3
 3c962b1:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c962b8:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c962bf:	korb   %k0,%k1,%k0
 3c962c3:	kandb  %k4,%k0,%k0
 3c962c7:	kmovd  %k0,%eax
 3c962cb:	cmp    %bpl,%al
 3c962ce:	jne    3c9632b <foreign_debug_check_skipping_batch+0x146>
 3c962d0:	mov    (%rdi),%rax
 3c962d3:	mov    0x80(%rax),%eax
 3c962d9:	vpbroadcastq %rax,%zmm1
 3c962df:	vpcmpgtq %zmm0,%zmm1,%k0{%k4}
 3c962e5:	kmovd  %k0,%eax
 3c962e9:	cmp    %bpl,%al
 3c962ec:	sete   %al
 3c962ef:	jne    3c9632d <foreign_debug_check_skipping_batch+0x148>
 3c962f1:	test   %bl,%bl
 3c962f3:	je     3c9632d <foreign_debug_check_skipping_batch+0x148>
 3c962f5:	cmp    $0xff,%bl
 3c962f8:	jne    3c96505 <foreign_debug_check_skipping_batch+0x320>
 3c962fe:	vpbroadcastq %xmm0,%zmm1
 3c96304:	vpcmpneqq %zmm1,%zmm0,%k0
 3c9630b:	kmovd  %k0,%eax
 3c9630f:	test   %al,%al
 3c96311:	jne    3c96505 <foreign_debug_check_skipping_batch+0x320>
 3c96317:	mov    0xc(%r11),%eax
 3c9631b:	mov    0x20(%rdi),%rcx
 3c9631f:	vpbroadcastq (%rcx,%rax,8),%zmm6
 3c96326:	jmp    3c96581 <foreign_debug_check_skipping_batch+0x39c>
 3c9632b:	xor    %eax,%eax
 3c9632d:	mov    %r12d,%ecx
 3c96330:	vpsrlq $0x3d,%zmm6,%zmm9
 3c96337:	and    %bl,%cl
 3c96339:	kmovd  %ecx,%k7
 3c9633d:	test   %al,%al
 3c9633f:	je     3c963f0 <foreign_debug_check_skipping_batch+0x20b>
 3c96345:	vpcmpeqq -0x384fc4f(%rip){1to8},%zmm9,%k1{%k7}        # 446700 <foreign_debug_test_merge.lane_counts+0x1120>
 3c9634f:	kmovd  %k1,%r14d
 3c96353:	test   %r14b,%r14b
 3c96356:	je     3c963f0 <foreign_debug_check_skipping_batch+0x20b>
 3c9635c:	vpsrlq $0x20,%zmm6,%zmm0
 3c96363:	vpandq -0x384fc5d(%rip){1to8},%zmm0,%zmm0        # 446710 <foreign_debug_test_merge.lane_counts+0x1130>
 3c9636d:	mov    $0xaaaa,%ax
 3c96371:	vptestmq -0x384fc73(%rip){1to8},%zmm6,%k2{%k1}        # 446708 <foreign_debug_test_merge.lane_counts+0x1128>
 3c9637b:	mov    0x30(%rdi),%rcx
 3c9637f:	kmovd  %eax,%k0
 3c96383:	movzbl %r14b,%eax
 3c96387:	tzcnt  %eax,%eax
 3c9638b:	knotw  %k0,%k3
 3c9638f:	vpbroadcastq %rax,%zmm3
 3c96395:	vmovdqa32 %zmm6,%zmm4{%k3}{z}
 3c9639b:	vpaddq %zmm2,%zmm4,%zmm1
 3c963a1:	vpermq %zmm0,%zmm3,%zmm3
 3c963a7:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c963ad:	vmovq  %xmm3,%rax
 3c963b2:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c963b8:	lea    (%rax,%rax,4),%rax
 3c963bc:	shl    $0x4,%rax
 3c963c0:	vpcmpleuq 0x10(%rcx,%rax,1){1to8},%zmm1,%k0{%k1}
 3c963c9:	kmovd  %k0,%r13d
 3c963cd:	knotb  %k1,%k0
 3c963d1:	kmovd  %k0,%eax
 3c963d5:	and    %r14b,%al
 3c963d8:	jne    3c966c2 <foreign_debug_check_skipping_batch+0x4dd>
 3c963de:	xor    %eax,%eax
 3c963e0:	cmp    %r14b,%r13b
 3c963e3:	jne    3c9646d <foreign_debug_check_skipping_batch+0x288>
 3c963e9:	and    %r15b,%r14b
 3c963ec:	je     3c963f4 <foreign_debug_check_skipping_batch+0x20f>
 3c963ee:	jmp    3c9646d <foreign_debug_check_skipping_batch+0x288>
 3c963f0:	test   %al,%al
 3c963f2:	je     3c9646b <foreign_debug_check_skipping_batch+0x286>
 3c963f4:	vpcmpeqq -0x384fd3e(%rip){1to8},%zmm9,%k1{%k7}        # 4466c0 <foreign_debug_test_merge.lane_counts+0x10e0>
 3c963fe:	vpcmpeqq -0x384fd20(%rip){1to8},%zmm9,%k0{%k6}        # 4466e8 <foreign_debug_test_merge.lane_counts+0x1108>
 3c96408:	kmovd  %k1,%ecx
 3c9640c:	kmovd  %k0,%eax
 3c96410:	and    %cl,%r15b
 3c96413:	or     %al,%r15b
 3c96416:	jne    3c9646b <foreign_debug_check_skipping_batch+0x286>
 3c96418:	vpandq -0x384fd2a(%rip){1to8},%zmm6,%zmm0        # 4466f8 <foreign_debug_test_merge.lane_counts+0x1118>
 3c96422:	vptestmq -0x384fd4c(%rip){1to8},%zmm8,%k2{%k4}        # 4466e0 <foreign_debug_test_merge.lane_counts+0x1100>
 3c9642c:	not    %bl
 3c9642e:	kmovd  %k5,%eax
 3c96432:	kmovd  %ebx,%k3
 3c96436:	or     %cl,%bl
 3c96438:	mov    %eax,%ecx
 3c9643a:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c96440:	not    %cl
 3c96442:	and    %r12b,%cl
 3c96445:	and    %bl,%cl
 3c96447:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c9644d:	vpaddq -0x384fd3f(%rip){1to8},%zmm1,%zmm1{%k2}        # 446718 <foreign_debug_test_merge.lane_counts+0x1138>
 3c96457:	vpcmpnleuq -0x384fd42(%rip){1to8},%zmm1,%k0        # 446720 <foreign_debug_test_merge.lane_counts+0x1140>
 3c96462:	kmovd  %k0,%esi
 3c96466:	test   %cl,%sil
 3c96469:	je     3c96482 <foreign_debug_check_skipping_batch+0x29d>
 3c9646b:	xor    %eax,%eax
 3c9646d:	add    $0x1b8,%rsp
 3c96474:	pop    %rbx
 3c96475:	pop    %r12
 3c96477:	pop    %r13
 3c96479:	pop    %r14
 3c9647b:	pop    %r15
 3c9647d:	pop    %rbp
 3c9647e:	vzeroupper
 3c96481:	ret
 3c96482:	vpaddq %zmm5,%zmm7,%zmm1
 3c96488:	test   %r9b,%r9b
 3c9648b:	jne    3c966ab <foreign_debug_check_skipping_batch+0x4c6>
 3c96491:	vpmovsxbq -0x384fd73(%rip),%zmm0        # 446728 <foreign_debug_test_merge.lane_counts+0x1148>
 3c9649b:	dec    %edx
 3c9649d:	shr    $1,%ebp
 3c9649f:	mov    (%r11),%r9
 3c964a2:	lea    (%rdx,%rdx,2),%rsi
 3c964a6:	mov    (%r11,%rsi,8),%rsi
 3c964aa:	vpermq %zmm5,%zmm0,%zmm0
 3c964b0:	vpcmpleuq %zmm0,%zmm1,%k0
 3c964b7:	kmovd  %k0,%ecx
 3c964bb:	and    %bpl,%cl
 3c964be:	cmpq   $0xffffffffffffffff,(%r8)
 3c964c2:	jne    3c964c7 <foreign_debug_check_skipping_batch+0x2e2>
 3c964c4:	mov    %r9,(%r8)
 3c964c7:	movzbl %al,%eax
 3c964ca:	xor    %edi,%edi
 3c964cc:	movzbl %cl,%ecx
 3c964cf:	bt     %edx,%eax
 3c964d2:	mov    $0xffffffffffffffff,%rdx
 3c964d9:	setb   %dil
 3c964dd:	lea    0x4(%rsi,%rdi,4),%rax
 3c964e2:	mov    0x8(%r8),%rdi
 3c964e6:	cmp    %rdi,%r9
 3c964e9:	cmovb  %rdx,%rax
 3c964ed:	cmp    %ecx,%ebp
 3c964ef:	cmovne %rdx,%rax
 3c964f3:	cmp    %rdx,%rdi
 3c964f6:	cmove  %rdi,%rax
 3c964fa:	mov    %rax,0x8(%r8)
 3c964fe:	mov    $0x1,%al
 3c96500:	jmp    3c9646d <foreign_debug_check_skipping_batch+0x288>
 3c96505:	mov    0x20(%rdi),%rax
 3c96509:	cmp    $0xff,%bl
 3c9650c:	je     3c96518 <foreign_debug_check_skipping_batch+0x333>
 3c9650e:	test   $0x1,%bl
 3c96511:	jne    3c96588 <foreign_debug_check_skipping_batch+0x3a3>
 3c96513:	xor    %r14d,%r14d
 3c96516:	jmp    3c96590 <foreign_debug_check_skipping_batch+0x3ab>
 3c96518:	mov    $0x410,%cx
 3c9651c:	vpmovsxbd -0x384fdf5(%rip),%ymm4        # 446730 <foreign_debug_test_merge.lane_counts+0x1150>
 3c96525:	vpmovsxbd -0x384fdf6(%rip),%ymm0        # 446738 <foreign_debug_test_merge.lane_counts+0x1158>
 3c9652e:	kmovd  %ecx,%k1
 3c96532:	mov    $0x4104,%cx
 3c96536:	vmovdqu32 0x8c(%r11),%zmm1{%k1}{z}
 3c96540:	kmovd  %ecx,%k1
 3c96544:	mov    $0x1041,%cx
 3c96548:	vmovdqu32 0x4c(%r11),%zmm6{%k1}{z}
 3c96552:	kmovd  %ecx,%k1
 3c96556:	vmovdqu32 0xc(%r11),%zmm3{%k1}{z}
 3c96560:	kxnorb %k0,%k0,%k1
 3c96564:	vpermi2d %zmm6,%zmm3,%zmm4
 3c9656a:	vpxor  %xmm6,%xmm6,%xmm6
 3c9656e:	vpermt2d %zmm1,%zmm0,%zmm4
 3c96574:	vpmovzxdq %ymm4,%zmm0
 3c9657a:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c96581:	mov    $0x1,%al
 3c96583:	jmp    3c9632d <foreign_debug_check_skipping_batch+0x148>
 3c96588:	mov    0xc(%r11),%ecx
 3c9658c:	mov    (%rax,%rcx,8),%r14
 3c96590:	test   $0x2,%bl
 3c96593:	jne    3c96599 <foreign_debug_check_skipping_batch+0x3b4>
 3c96595:	xor    %esi,%esi
 3c96597:	jmp    3c965a1 <foreign_debug_check_skipping_batch+0x3bc>
 3c96599:	mov    0x24(%r11),%ecx
 3c9659d:	mov    (%rax,%rcx,8),%rsi
 3c965a1:	test   $0x4,%bl
 3c965a4:	jne    3c965ab <foreign_debug_check_skipping_batch+0x3c6>
 3c965a6:	xor    %r13d,%r13d
 3c965a9:	jmp    3c965b9 <foreign_debug_check_skipping_batch+0x3d4>
 3c965ab:	mov    %rsi,%rcx
 3c965ae:	mov    0x3c(%r11),%esi
 3c965b2:	mov    (%rax,%rsi,8),%r13
 3c965b6:	mov    %rcx,%rsi
 3c965b9:	mov    %r8,0x20(%rsp)
 3c965be:	test   $0x8,%bl
 3c965c1:	jne    3c965c8 <foreign_debug_check_skipping_batch+0x3e3>
 3c965c3:	xor    %r8d,%r8d
 3c965c6:	jmp    3c965d0 <foreign_debug_check_skipping_batch+0x3eb>
 3c965c8:	mov    0x54(%r11),%r8d
 3c965cc:	mov    (%rax,%r8,8),%r8
 3c965d0:	mov    %r9d,0xc(%rsp)
 3c965d5:	mov    %rdx,0x18(%rsp)
 3c965da:	test   $0x10,%bl
 3c965dd:	jne    3c965e4 <foreign_debug_check_skipping_batch+0x3ff>
 3c965df:	xor    %r9d,%r9d
 3c965e2:	jmp    3c965ec <foreign_debug_check_skipping_batch+0x407>
 3c965e4:	mov    0x6c(%r11),%r9d
 3c965e8:	mov    (%rax,%r9,8),%r9
 3c965ec:	test   $0x20,%bl
 3c965ef:	jne    3c965f6 <foreign_debug_check_skipping_batch+0x411>
 3c965f1:	xor    %r10d,%r10d
 3c965f4:	jmp    3c96601 <foreign_debug_check_skipping_batch+0x41c>
 3c965f6:	mov    0x84(%r11),%r10d
 3c965fd:	mov    (%rax,%r10,8),%r10
 3c96601:	test   $0x40,%bl
 3c96604:	jne    3c9660e <foreign_debug_check_skipping_batch+0x429>
 3c96606:	mov    %r11,%rcx
 3c96609:	xor    %r11d,%r11d
 3c9660c:	jmp    3c9661c <foreign_debug_check_skipping_batch+0x437>
 3c9660e:	mov    %r11,%rcx
 3c96611:	mov    0x9c(%r11),%r11d
 3c96618:	mov    (%rax,%r11,8),%r11
 3c9661c:	test   %bl,%bl
 3c9661e:	js     3c96624 <foreign_debug_check_skipping_batch+0x43f>
 3c96620:	xor    %eax,%eax
 3c96622:	jmp    3c96647 <foreign_debug_check_skipping_batch+0x462>
 3c96624:	mov    %r8,%rdx
 3c96627:	mov    %r13,%r8
 3c9662a:	mov    %rsi,%r13
 3c9662d:	mov    %r14,%rsi
 3c96630:	mov    0xb4(%rcx),%r14d
 3c96637:	mov    (%rax,%r14,8),%rax
 3c9663b:	mov    %rsi,%r14
 3c9663e:	mov    %r13,%rsi
 3c96641:	mov    %r8,%r13
 3c96644:	mov    %rdx,%r8
 3c96647:	vmovq  %rax,%xmm0
 3c9664c:	vmovq  %r11,%xmm1
 3c96651:	vmovq  %r9,%xmm3
 3c96656:	mov    0x18(%rsp),%rdx
 3c9665b:	mov    0xc(%rsp),%r9d
 3c96660:	vmovq  %rsi,%xmm4
 3c96665:	mov    $0x1,%al
 3c96667:	mov    %rcx,%r11
 3c9666a:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c9666e:	vmovq  %r10,%xmm1
 3c96673:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96677:	vmovq  %r13,%xmm3
 3c9667c:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c96682:	vmovq  %r8,%xmm1
 3c96687:	mov    0x20(%rsp),%r8
 3c9668c:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96690:	vmovq  %r14,%xmm3
 3c96695:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c96699:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c9669f:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c966a6:	jmp    3c9632d <foreign_debug_check_skipping_batch+0x148>
 3c966ab:	movzbl %r12b,%esi
 3c966af:	mov    %r8,%rdi
 3c966b2:	vmovdqa64 %zmm5,%zmm0
 3c966b8:	call   3c967b1 <foreign_debug_checked_fields>
 3c966bd:	jmp    3c964fe <foreign_debug_check_skipping_batch+0x319>
 3c966c2:	movzbl %al,%esi
 3c966c5:	mov    %r8,0x20(%rsp)
 3c966ca:	mov    %rdx,0x18(%rsp)
 3c966cf:	mov    %r11,0x28(%rsp)
 3c966d4:	vmovdqu64 %zmm5,0x170(%rsp)
 3c966df:	vmovdqu64 %zmm2,0x130(%rsp)
 3c966ea:	mov    %r9d,0xc(%rsp)
 3c966ef:	vmovdqu64 %zmm7,0xf0(%rsp)
 3c966fa:	vmovdqu64 %zmm8,0xb0(%rsp)
 3c96705:	kmovw  %k4,0x16(%rsp)
 3c9670b:	kmovw  %k5,0x14(%rsp)
 3c96711:	kmovw  %k6,0x12(%rsp)
 3c96717:	vmovdqu64 %zmm6,0x70(%rsp)
 3c96722:	vmovdqu64 %zmm9,0x30(%rsp)
 3c9672d:	kmovw  %k7,0x10(%rsp)
 3c96733:	call   3c96187 <foreign_debug_strings_further>
 3c96738:	vmovdqu64 0x30(%rsp),%zmm9
 3c96743:	vmovdqu64 0x70(%rsp),%zmm6
 3c9674e:	vmovdqu64 0xb0(%rsp),%zmm8
 3c96759:	vmovdqu64 0xf0(%rsp),%zmm7
 3c96764:	vmovdqu64 0x130(%rsp),%zmm2
 3c9676f:	vmovdqu64 0x170(%rsp),%zmm5
 3c9677a:	kmovw  0x10(%rsp),%k7
 3c96780:	kmovw  0x12(%rsp),%k6
 3c96786:	kmovw  0x14(%rsp),%k5
 3c9678c:	kmovw  0x16(%rsp),%k4
 3c96792:	mov    0xc(%rsp),%r9d
 3c96797:	mov    0x28(%rsp),%r11
 3c9679c:	mov    0x18(%rsp),%rdx
 3c967a1:	mov    0x20(%rsp),%r8
 3c967a6:	or     %r13b,%al
 3c967a9:	mov    %eax,%r13d
 3c967ac:	jmp    3c963de <foreign_debug_check_skipping_batch+0x1f9>
