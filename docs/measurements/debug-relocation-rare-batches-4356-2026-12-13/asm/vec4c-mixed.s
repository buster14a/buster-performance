0000000003c1b060 <foreign_debug_check_mixed_batch>:
 3c1b060:	push   %rbp
 3c1b061:	push   %r15
 3c1b063:	push   %r14
 3c1b065:	push   %r13
 3c1b067:	push   %r12
 3c1b069:	push   %rbx
 3c1b06a:	sub    $0x1f8,%rsp
 3c1b071:	vpandq -0x37bb603(%rip){1to8},%zmm1,%zmm3        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b07b:	vpbroadcastq -0x37bb66d(%rip),%zmm4        # 45fa18 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b085:	mov    $0xff,%eax
 3c1b08a:	vpbroadcastq -0x37bb654(%rip),%zmm7        # 45fa40 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b094:	vmovdqa64 %zmm0,%zmm5
 3c1b09a:	vpxor  %xmm0,%xmm0,%xmm0
 3c1b09e:	vmovdqu %ymm0,0x10(%rdi)
 3c1b0a3:	vmovdqu %ymm0,(%rdi)
 3c1b0a7:	vpsrlq $0x20,%zmm1,%zmm0
 3c1b0ae:	mov    %rdi,%rbx
 3c1b0b1:	vpxor  %xmm6,%xmm6,%xmm6
 3c1b0b5:	bzhi   %r8d,%eax,%ebp
 3c1b0ba:	kmovd  %ebp,%k3
 3c1b0be:	vptestmq %zmm0,%zmm0,%k5{%k3}
 3c1b0c4:	vpsllvq %zmm3,%zmm4,%zmm8
 3c1b0ca:	kmovd  %k5,%r12d
 3c1b0ce:	vptestmq -0x37bb6b8(%rip){1to8},%zmm8,%k0{%k3}        # 45fa20 <foreign_debug_test_merge.lane_counts+0x6a0>
 3c1b0d8:	vptestmq -0x37bb6ba(%rip){1to8},%zmm8,%k4{%k3}        # 45fa28 <foreign_debug_test_merge.lane_counts+0x6a8>
 3c1b0e2:	vpsllq $0x3f,%zmm8,%zmm1
 3c1b0e9:	kmovd  %k0,%eax
 3c1b0ed:	vpmovq2m %zmm1,%k0
 3c1b0f3:	vpbroadcastq -0x37bb6b5(%rip),%zmm7{%k4}        # 45fa48 <foreign_debug_test_merge.lane_counts+0x6c8>
 3c1b0fd:	kandb  %k3,%k0,%k1
 3c1b101:	kmovd  %k1,%r11d
 3c1b105:	vptestmq -0x37bb6df(%rip){1to8},%zmm8,%k1{%k3}        # 45fa30 <foreign_debug_test_merge.lane_counts+0x6b0>
 3c1b10f:	mov    %r11d,%r15d
 3c1b112:	not    %r15b
 3c1b115:	and    %bpl,%r15b
 3c1b118:	kmovd  %k1,%r10d
 3c1b11c:	cmp    %bpl,%al
 3c1b11f:	jne    3c1b1ac <foreign_debug_check_mixed_batch+0x14c>
 3c1b125:	vpbroadcastq 0x10(%rsi),%zmm1
 3c1b12c:	vpsubq %zmm5,%zmm1,%zmm3
 3c1b132:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c1b139:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c1b140:	korb   %k0,%k1,%k0
 3c1b144:	kandb  %k3,%k0,%k0
 3c1b148:	kmovd  %k0,%eax
 3c1b14c:	cmp    %bpl,%al
 3c1b14f:	jne    3c1b1ac <foreign_debug_check_mixed_batch+0x14c>
 3c1b151:	mov    (%rsi),%rax
 3c1b154:	mov    0x80(%rax),%eax
 3c1b15a:	vpbroadcastq %rax,%zmm1
 3c1b160:	vpcmpgtq %zmm0,%zmm1,%k0{%k3}
 3c1b166:	kmovd  %k0,%eax
 3c1b16a:	cmp    %bpl,%al
 3c1b16d:	sete   %al
 3c1b170:	jne    3c1b1ae <foreign_debug_check_mixed_batch+0x14e>
 3c1b172:	test   %r12b,%r12b
 3c1b175:	je     3c1b1ae <foreign_debug_check_mixed_batch+0x14e>
 3c1b177:	cmp    $0xff,%r12b
 3c1b17b:	jne    3c1b3b4 <foreign_debug_check_mixed_batch+0x354>
 3c1b181:	vpbroadcastq %xmm0,%zmm1
 3c1b187:	vpcmpneqq %zmm1,%zmm0,%k0
 3c1b18e:	kmovd  %k0,%eax
 3c1b192:	test   %al,%al
 3c1b194:	jne    3c1b3b4 <foreign_debug_check_mixed_batch+0x354>
 3c1b19a:	mov    0xc(%rdx),%eax
 3c1b19d:	mov    0x20(%rsi),%rdi
 3c1b1a1:	vpbroadcastq (%rdi,%rax,8),%zmm6
 3c1b1a8:	mov    $0x1,%al
 3c1b1aa:	jmp    3c1b1ae <foreign_debug_check_mixed_batch+0x14e>
 3c1b1ac:	xor    %eax,%eax
 3c1b1ae:	mov    %r15d,%edi
 3c1b1b1:	vpsrlq $0x3d,%zmm6,%zmm9
 3c1b1b8:	and    %r12b,%dil
 3c1b1bb:	kmovd  %edi,%k6
 3c1b1bf:	test   %al,%al
 3c1b1c1:	je     3c1b26b <foreign_debug_check_mixed_batch+0x20b>
 3c1b1c7:	vpcmpeqq -0x37bb779(%rip){1to8},%zmm9,%k1{%k6}        # 45fa58 <foreign_debug_test_merge.lane_counts+0x6d8>
 3c1b1d1:	kmovd  %k1,%r14d
 3c1b1d5:	test   %r14b,%r14b
 3c1b1d8:	je     3c1b26b <foreign_debug_check_mixed_batch+0x20b>
 3c1b1de:	vpsrlq $0x20,%zmm6,%zmm0
 3c1b1e5:	vpandq -0x37bb787(%rip){1to8},%zmm0,%zmm0        # 45fa68 <foreign_debug_test_merge.lane_counts+0x6e8>
 3c1b1ef:	vpandq -0x37bb781(%rip){1to8},%zmm6,%zmm4        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b1f9:	movzbl %r14b,%eax
 3c1b1fd:	vptestmq -0x37bb7a7(%rip){1to8},%zmm6,%k2{%k1}        # 45fa60 <foreign_debug_test_merge.lane_counts+0x6e0>
 3c1b207:	mov    0x30(%rsi),%rdi
 3c1b20b:	tzcnt  %eax,%eax
 3c1b20f:	vpbroadcastq %rax,%zmm3
 3c1b215:	vpermq %zmm0,%zmm3,%zmm3
 3c1b21b:	vpaddq %zmm2,%zmm4,%zmm1
 3c1b221:	vmovq  %xmm3,%rax
 3c1b226:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c1b22c:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c1b232:	lea    (%rax,%rax,4),%rax
 3c1b236:	shl    $0x4,%rax
 3c1b23a:	vpcmpleuq 0x10(%rdi,%rax,1){1to8},%zmm1,%k0{%k1}
 3c1b243:	kmovd  %k0,%r13d
 3c1b247:	knotb  %k1,%k0
 3c1b24b:	kmovd  %k0,%eax
 3c1b24f:	and    %r14b,%al
 3c1b252:	jne    3c1b596 <foreign_debug_check_mixed_batch+0x536>
 3c1b258:	cmp    %r14b,%r13b
 3c1b25b:	jne    3c1b2eb <foreign_debug_check_mixed_batch+0x28b>
 3c1b261:	and    %r10b,%r14b
 3c1b264:	je     3c1b26f <foreign_debug_check_mixed_batch+0x20f>
 3c1b266:	jmp    3c1b2eb <foreign_debug_check_mixed_batch+0x28b>
 3c1b26b:	test   %al,%al
 3c1b26d:	je     3c1b2eb <foreign_debug_check_mixed_batch+0x28b>
 3c1b26f:	vpcmpeqq -0x37bb861(%rip){1to8},%zmm9,%k1{%k6}        # 45fa18 <foreign_debug_test_merge.lane_counts+0x698>
 3c1b279:	vpcmpeqq -0x37bb843(%rip){1to8},%zmm9,%k0{%k5}        # 45fa40 <foreign_debug_test_merge.lane_counts+0x6c0>
 3c1b283:	kmovd  %k1,%edi
 3c1b287:	kmovd  %k0,%eax
 3c1b28b:	and    %dil,%r10b
 3c1b28e:	or     %al,%r10b
 3c1b291:	jne    3c1b2eb <foreign_debug_check_mixed_batch+0x28b>
 3c1b293:	vpandq -0x37bb84d(%rip){1to8},%zmm6,%zmm0        # 45fa50 <foreign_debug_test_merge.lane_counts+0x6d0>
 3c1b29d:	vptestmq -0x37bb86f(%rip){1to8},%zmm8,%k2{%k3}        # 45fa38 <foreign_debug_test_merge.lane_counts+0x6b8>
 3c1b2a7:	not    %r12b
 3c1b2aa:	kmovd  %k4,%eax
 3c1b2ae:	kmovd  %r12d,%k3
 3c1b2b3:	or     %dil,%r12b
 3c1b2b6:	mov    %eax,%edi
 3c1b2b8:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c1b2be:	not    %dil
 3c1b2c1:	and    %r15b,%dil
 3c1b2c4:	and    %r12b,%dil
 3c1b2c7:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c1b2cd:	vpaddq -0x37bb867(%rip){1to8},%zmm1,%zmm1{%k2}        # 45fa70 <foreign_debug_test_merge.lane_counts+0x6f0>
 3c1b2d7:	vpcmpnleuq -0x37bb86a(%rip){1to8},%zmm1,%k0        # 45fa78 <foreign_debug_test_merge.lane_counts+0x6f8>
 3c1b2e2:	kmovd  %k0,%r10d
 3c1b2e6:	test   %dil,%r10b
 3c1b2e9:	je     3c1b331 <foreign_debug_check_mixed_batch+0x2d1>
 3c1b2eb:	mov    %r8d,%eax
 3c1b2ee:	add    %rcx,%rax
 3c1b2f1:	lea    0x40(%rsp),%rdi
 3c1b2f6:	mov    %rcx,%rdx
 3c1b2f9:	mov    %r9,%r8
 3c1b2fc:	mov    %rax,%rcx
 3c1b2ff:	vzeroupper
 3c1b302:	call   3c1b710 <foreign_debug_check>
 3c1b307:	vmovdqu 0x50(%rsp),%ymm1
 3c1b30d:	vmovdqu 0x40(%rsp),%ymm0
 3c1b313:	vmovdqu %ymm1,0x10(%rbx)
 3c1b318:	vmovdqu %ymm0,(%rbx)
 3c1b31c:	add    $0x1f8,%rsp
 3c1b323:	pop    %rbx
 3c1b324:	pop    %r12
 3c1b326:	pop    %r13
 3c1b328:	pop    %r14
 3c1b32a:	pop    %r15
 3c1b32c:	pop    %rbp
 3c1b32d:	vzeroupper
 3c1b330:	ret
 3c1b331:	vpaddq %zmm5,%zmm7,%zmm1
 3c1b337:	test   %r11b,%r11b
 3c1b33a:	jne    3c1b573 <foreign_debug_check_mixed_batch+0x513>
 3c1b340:	vmovdqa64 -0x37c594a(%rip),%zmm0        # 455a00 <link_test_kinds.counts+0x5720>
 3c1b34a:	dec    %r8d
 3c1b34d:	shr    $1,%bpl
 3c1b350:	mov    (%rdx),%rsi
 3c1b353:	lea    (%r8,%r8,2),%rdi
 3c1b357:	mov    (%rdx,%rdi,8),%rdx
 3c1b35b:	vpermq %zmm5,%zmm0,%zmm0
 3c1b361:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1b368:	kmovd  %k0,%ecx
 3c1b36c:	and    %bpl,%cl
 3c1b36f:	cmpq   $0xffffffffffffffff,(%r9)
 3c1b373:	jne    3c1b378 <foreign_debug_check_mixed_batch+0x318>
 3c1b375:	mov    %rsi,(%r9)
 3c1b378:	movzbl %al,%eax
 3c1b37b:	xor    %edi,%edi
 3c1b37d:	bt     %r8d,%eax
 3c1b381:	mov    0x8(%r9),%r8
 3c1b385:	setb   %dil
 3c1b389:	lea    0x4(%rdx,%rdi,4),%rax
 3c1b38e:	mov    $0xffffffffffffffff,%rdi
 3c1b395:	cmp    %r8,%rsi
 3c1b398:	cmovb  %rdi,%rax
 3c1b39c:	cmp    %cl,%bpl
 3c1b39f:	cmovne %rdi,%rax
 3c1b3a3:	cmp    $0xffffffffffffffff,%r8
 3c1b3a7:	cmove  %r8,%rax
 3c1b3ab:	mov    %rax,0x8(%r9)
 3c1b3af:	jmp    3c1b31c <foreign_debug_check_mixed_batch+0x2bc>
 3c1b3b4:	mov    0x20(%rsi),%rax
 3c1b3b8:	cmp    $0xff,%r12b
 3c1b3bc:	je     3c1b3dc <foreign_debug_check_mixed_batch+0x37c>
 3c1b3be:	test   %r12b,%r12b
 3c1b3c1:	js     3c1b44a <foreign_debug_check_mixed_batch+0x3ea>
 3c1b3c7:	xor    %r13d,%r13d
 3c1b3ca:	test   $0x40,%r12b
 3c1b3ce:	jne    3c1b45e <foreign_debug_check_mixed_batch+0x3fe>
 3c1b3d4:	xor    %r14d,%r14d
 3c1b3d7:	jmp    3c1b468 <foreign_debug_check_mixed_batch+0x408>
 3c1b3dc:	mov    $0x410,%di
 3c1b3e0:	vmovdqa -0x37b9d28(%rip),%ymm4        # 4616c0 <foreign_order_sort.masks8+0xfb0>
 3c1b3e8:	vmovdqa -0x37b9d50(%rip),%ymm0        # 4616a0 <foreign_order_sort.masks8+0xf90>
 3c1b3f0:	kmovd  %edi,%k1
 3c1b3f4:	mov    $0x4104,%di
 3c1b3f8:	vmovdqu32 0x8c(%rdx),%zmm1{%k1}{z}
 3c1b402:	kmovd  %edi,%k1
 3c1b406:	mov    $0x1041,%di
 3c1b40a:	vmovdqu32 0x4c(%rdx),%zmm6{%k1}{z}
 3c1b414:	kmovd  %edi,%k1
 3c1b418:	vmovdqu32 0xc(%rdx),%zmm3{%k1}{z}
 3c1b422:	kxnorb %k0,%k0,%k1
 3c1b426:	vpermi2d %zmm6,%zmm3,%zmm4
 3c1b42c:	vpxor  %xmm6,%xmm6,%xmm6
 3c1b430:	vpermt2d %zmm1,%zmm0,%zmm4
 3c1b436:	vpmovzxdq %ymm4,%zmm0
 3c1b43c:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c1b443:	mov    $0x1,%al
 3c1b445:	jmp    3c1b1ae <foreign_debug_check_mixed_batch+0x14e>
 3c1b44a:	mov    0xb4(%rdx),%edi
 3c1b450:	mov    (%rax,%rdi,8),%r13
 3c1b454:	test   $0x40,%r12b
 3c1b458:	je     3c1b3d4 <foreign_debug_check_mixed_batch+0x374>
 3c1b45e:	mov    0x9c(%rdx),%edi
 3c1b464:	mov    (%rax,%rdi,8),%r14
 3c1b468:	test   $0x20,%r12b
 3c1b46c:	jne    3c1b479 <foreign_debug_check_mixed_batch+0x419>
 3c1b46e:	movq   $0x0,0x20(%rsp)
 3c1b477:	jmp    3c1b488 <foreign_debug_check_mixed_batch+0x428>
 3c1b479:	mov    0x84(%rdx),%edi
 3c1b47f:	mov    (%rax,%rdi,8),%rdi
 3c1b483:	mov    %rdi,0x20(%rsp)
 3c1b488:	test   $0x10,%r12b
 3c1b48c:	jne    3c1b492 <foreign_debug_check_mixed_batch+0x432>
 3c1b48e:	xor    %edi,%edi
 3c1b490:	jmp    3c1b499 <foreign_debug_check_mixed_batch+0x439>
 3c1b492:	mov    0x6c(%rdx),%edi
 3c1b495:	mov    (%rax,%rdi,8),%rdi
 3c1b499:	mov    %r10d,0x8(%rsp)
 3c1b49e:	test   $0x8,%r12b
 3c1b4a2:	jne    3c1b4af <foreign_debug_check_mixed_batch+0x44f>
 3c1b4a4:	movq   $0x0,0x18(%rsp)
 3c1b4ad:	jmp    3c1b4bc <foreign_debug_check_mixed_batch+0x45c>
 3c1b4af:	mov    0x54(%rdx),%r10d
 3c1b4b3:	mov    (%rax,%r10,8),%r10
 3c1b4b7:	mov    %r10,0x18(%rsp)
 3c1b4bc:	test   $0x4,%r12b
 3c1b4c0:	jne    3c1b4c7 <foreign_debug_check_mixed_batch+0x467>
 3c1b4c2:	xor    %r10d,%r10d
 3c1b4c5:	jmp    3c1b4cf <foreign_debug_check_mixed_batch+0x46f>
 3c1b4c7:	mov    0x3c(%rdx),%r10d
 3c1b4cb:	mov    (%rax,%r10,8),%r10
 3c1b4cf:	mov    %r11d,0xc(%rsp)
 3c1b4d4:	test   $0x2,%r12b
 3c1b4d8:	jne    3c1b4df <foreign_debug_check_mixed_batch+0x47f>
 3c1b4da:	xor    %r11d,%r11d
 3c1b4dd:	jmp    3c1b4e7 <foreign_debug_check_mixed_batch+0x487>
 3c1b4df:	mov    0x24(%rdx),%r11d
 3c1b4e3:	mov    (%rax,%r11,8),%r11
 3c1b4e7:	test   $0x1,%r12b
 3c1b4eb:	jne    3c1b4f1 <foreign_debug_check_mixed_batch+0x491>
 3c1b4ed:	xor    %eax,%eax
 3c1b4ef:	jmp    3c1b515 <foreign_debug_check_mixed_batch+0x4b5>
 3c1b4f1:	mov    %r10,0x28(%rsp)
 3c1b4f6:	mov    %rdi,%r10
 3c1b4f9:	mov    %r14,%rdi
 3c1b4fc:	mov    %r13,%r14
 3c1b4ff:	mov    0xc(%rdx),%r13d
 3c1b503:	mov    (%rax,%r13,8),%rax
 3c1b507:	mov    %r14,%r13
 3c1b50a:	mov    %rdi,%r14
 3c1b50d:	mov    %r10,%rdi
 3c1b510:	mov    0x28(%rsp),%r10
 3c1b515:	vmovq  %r13,%xmm0
 3c1b51a:	vmovq  %r14,%xmm1
 3c1b51f:	vmovq  %rdi,%xmm3
 3c1b524:	vmovq  %r11,%xmm4
 3c1b529:	mov    0xc(%rsp),%r11d
 3c1b52e:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c1b532:	vmovq  0x20(%rsp),%xmm1
 3c1b538:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c1b53c:	vmovq  %r10,%xmm3
 3c1b541:	mov    0x8(%rsp),%r10d
 3c1b546:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c1b54c:	vmovq  0x18(%rsp),%xmm1
 3c1b552:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c1b556:	vmovq  %rax,%xmm3
 3c1b55b:	mov    $0x1,%al
 3c1b55d:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c1b561:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c1b567:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c1b56e:	jmp    3c1b1ae <foreign_debug_check_mixed_batch+0x14e>
 3c1b573:	movzbl %r15b,%esi
 3c1b577:	mov    %r9,%rdi
 3c1b57a:	vmovdqa64 %zmm5,%zmm0
 3c1b580:	add    $0x1f8,%rsp
 3c1b587:	pop    %rbx
 3c1b588:	pop    %r12
 3c1b58a:	pop    %r13
 3c1b58c:	pop    %r14
 3c1b58e:	pop    %r15
 3c1b590:	pop    %rbp
 3c1b591:	jmp    3c1bb65 <foreign_debug_checked_fields>
 3c1b596:	movzbl %al,%eax
 3c1b599:	mov    %rsi,0x20(%rsp)
 3c1b59e:	mov    %rsi,%rdi
 3c1b5a1:	mov    %r9,0x18(%rsp)
 3c1b5a6:	mov    %r8,0x38(%rsp)
 3c1b5ab:	mov    %rdx,0x28(%rsp)
 3c1b5b0:	mov    %rcx,0x30(%rsp)
 3c1b5b5:	vmovdqu64 %zmm5,0x1b0(%rsp)
 3c1b5c0:	vmovdqu64 %zmm2,0x170(%rsp)
 3c1b5cb:	mov    %r11d,0xc(%rsp)
 3c1b5d0:	vmovdqu64 %zmm7,0x130(%rsp)
 3c1b5db:	vmovdqu64 %zmm8,0xf0(%rsp)
 3c1b5e6:	kmovw  %k3,0x16(%rsp)
 3c1b5ec:	kmovw  %k4,0x14(%rsp)
 3c1b5f2:	mov    %r10d,0x8(%rsp)
 3c1b5f7:	kmovw  %k5,0x12(%rsp)
 3c1b5fd:	vmovdqu64 %zmm6,0xb0(%rsp)
 3c1b608:	vmovdqu64 %zmm9,0x70(%rsp)
 3c1b613:	kmovw  %k6,0x10(%rsp)
 3c1b619:	mov    %eax,%esi
 3c1b61b:	call   3c1b6b1 <foreign_debug_strings_further>
 3c1b620:	vmovdqu64 0x70(%rsp),%zmm9
 3c1b62b:	vmovdqu64 0xb0(%rsp),%zmm6
 3c1b636:	vmovdqu64 0xf0(%rsp),%zmm8
 3c1b641:	vmovdqu64 0x130(%rsp),%zmm7
 3c1b64c:	vmovdqu64 0x170(%rsp),%zmm2
 3c1b657:	vmovdqu64 0x1b0(%rsp),%zmm5
 3c1b662:	kmovw  0x10(%rsp),%k6
 3c1b668:	kmovw  0x12(%rsp),%k5
 3c1b66e:	mov    0x8(%rsp),%r10d
 3c1b673:	kmovw  0x14(%rsp),%k4
 3c1b679:	kmovw  0x16(%rsp),%k3
 3c1b67f:	mov    0xc(%rsp),%r11d
 3c1b684:	mov    0x20(%rsp),%rsi
 3c1b689:	mov    0x30(%rsp),%rcx
 3c1b68e:	mov    0x28(%rsp),%rdx
 3c1b693:	mov    0x38(%rsp),%r8
 3c1b698:	mov    0x18(%rsp),%r9
 3c1b69d:	or     %r13b,%al
 3c1b6a0:	mov    %eax,%r13d
 3c1b6a3:	cmp    %r14b,%r13b
 3c1b6a6:	je     3c1b261 <foreign_debug_check_mixed_batch+0x201>
 3c1b6ac:	jmp    3c1b2eb <foreign_debug_check_mixed_batch+0x28b>
