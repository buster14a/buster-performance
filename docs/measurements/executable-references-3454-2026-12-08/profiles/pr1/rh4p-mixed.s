
rf/compiler-rh4p:     file format elf64-x86-64


Disassembly of section .text.buster_start:

Disassembly of section .text.buster_checker:

Disassembly of section .text:

00000000039d9430 <executable_resolve_mixed>:
 39d9430:	push   %rbp
 39d9431:	push   %r15
 39d9433:	push   %r14
 39d9435:	push   %r13
 39d9437:	push   %r12
 39d9439:	push   %rbx
 39d943a:	sub    $0x98,%rsp
 39d9441:	mov    0x60(%rdi),%r10
 39d9445:	mov    %r9d,%r11d
 39d9448:	kmovd  %r9d,%k1
 39d944d:	shr    $0x8,%r11d
 39d9451:	vpxor  %xmm2,%xmm2,%xmm2
 39d9455:	vextracti64x4 $0x1,%zmm0,%ymm3
 39d945c:	movzwl 0xd0(%rsp),%eax
 39d9464:	mov    0x80(%rdi),%r12
 39d946b:	vpxor  %xmm1,%xmm1,%xmm1
 39d946f:	vptestmd %zmm0,%zmm0,%k0
 39d9475:	not    %r9d
 39d9478:	mov    %rdx,%rbx
 39d947b:	kmovd  %k0,%ebp
 39d947f:	and    %r8d,%ebp
 39d9482:	and    %bp,%r9w
 39d9486:	vpgatherdq (%r10,%ymm0,8),%zmm2{%k1}
 39d948d:	kmovd  %r11d,%k1
 39d9492:	vpgatherdq (%r10,%ymm3,8),%zmm1{%k1}
 39d9499:	je     39d959a <executable_resolve_mixed+0x16a>
 39d949f:	mov    %ebp,%r15d
 39d94a2:	mov    0x6c(%rdi),%ebp
 39d94a5:	mov    0x20(%rdi),%r11
 39d94a9:	mov    $0x4,%r14d
 39d94af:	vpaddd -0x35416dd(%rip){1to16},%zmm0,%zmm5        # 497ddc <static_test_lane_counts+0xac>
 39d94b9:	vpxor  %xmm8,%xmm8,%xmm8
 39d94be:	vpxor  %xmm7,%xmm7,%xmm7
 39d94c2:	cmp    $0x4,%ebp
 39d94c5:	cmovb  %ebp,%r14d
 39d94c9:	mov    $0xf,%ebp
 39d94ce:	bzhi   %r14d,%ebp,%ebp
 39d94d3:	kmovd  %ebp,%k1
 39d94d7:	vpmovzxdq %ymm5,%zmm6
 39d94dd:	vextracti64x4 $0x1,%zmm5,%ymm5
 39d94e4:	vmovdqu8 (%r11),%xmm4{%k1}{z}
 39d94ea:	kmovd  %r9d,%k1
 39d94ef:	vpcmpltud -0x3541722(%rip){1to16},%zmm0,%k2{%k1}        # 497dd8 <static_test_lane_counts+0xa8>
 39d94fa:	vpmovzxdq %ymm5,%zmm5
 39d9500:	knotw  %k2,%k0
 39d9504:	vpbroadcastd %xmm4,%zmm4
 39d950a:	kmovd  %k0,%ebp
 39d950e:	and    %r9d,%ebp
 39d9511:	shr    $0x8,%r9d
 39d9515:	mov    %ebp,%r14d
 39d9518:	kmovd  %ebp,%k4
 39d951c:	shr    $0x8,%r14d
 39d9520:	kmovd  %ebp,%k3
 39d9524:	mov    %r15d,%ebp
 39d9527:	vpgatherqd (%r11,%zmm6,1),%ymm8{%k4}
 39d952e:	kmovd  %r14d,%k4
 39d9533:	vpgatherqd (%r11,%zmm5,1),%ymm7{%k4}
 39d953a:	vpmovzxdq %ymm0,%zmm5
 39d9540:	vpslld $0x3,%zmm0,%zmm0
 39d9547:	vpsrlvd %zmm0,%zmm4,%zmm0
 39d954d:	vinserti64x4 $0x1,%ymm7,%zmm8,%zmm6
 39d9554:	vpsrld $0x18,%zmm6,%zmm4{%k3}{z}
 39d955b:	vpandd -0x354177d(%rip){1to16},%zmm0,%zmm4{%k2}        # 497de8 <static_test_lane_counts+0xb8>
 39d9565:	vpaddd -0x354178f(%rip){1to16},%zmm4,%zmm0        # 497de0 <static_test_lane_counts+0xb0>
 39d956f:	vpcmpltud -0x3541796(%rip){1to16},%zmm0,%k0{%k1}        # 497de4 <static_test_lane_counts+0xb4>
 39d957a:	vpmovzxdq %ymm3,%zmm0
 39d9580:	vpgatherqq (%r10,%zmm5,8),%zmm2{%k1}
 39d9587:	kmovd  %r9d,%k1
 39d958c:	vpgatherqq (%r10,%zmm0,8),%zmm1{%k1}
 39d9593:	kmovd  %k0,%r9d
 39d9597:	or     %r9d,%eax
 39d959a:	movzwl %r8w,%r9d
 39d959e:	mov    %ecx,%edx
 39d95a0:	movzwl %ax,%r15d
 39d95a4:	mov    0x990(%rbx),%eax
 39d95aa:	mov    $0x0,%r11d
 39d95b0:	kmovd  %r9d,%k1
 39d95b5:	mov    %r9d,%r8d
 39d95b8:	shr    $0x8,%r8d
 39d95bc:	add    0x3f0(%rbx),%eax
 39d95c2:	cmpb   $0x1,(%rbx)
 39d95c5:	vmovdqu64 (%r12,%rdx,8),%zmm0{%k1}{z}
 39d95cc:	kmovd  %r8d,%k1
 39d95d1:	vpaddq %zmm2,%zmm0,%zmm5
 39d95d7:	vmovdqu64 0x40(%r12,%rdx,8),%zmm0{%k1}{z}
 39d95df:	kmovd  %r15d,%k1
 39d95e4:	vpmovqd %zmm5,%ymm2
 39d95ea:	vpaddq %zmm1,%zmm0,%zmm1
 39d95f0:	vpmovqd %zmm1,%ymm3
 39d95f6:	vinserti64x4 $0x1,%ymm3,%zmm2,%zmm0
 39d95fd:	vpbroadcastd %eax,%zmm2
 39d9603:	jne    39d9664 <executable_resolve_mixed+0x234>
 39d9605:	mov    0x48(%rsi),%rax
 39d9609:	mov    0x318(%rsi),%r10
 39d9610:	mov    %edx,%r8d
 39d9613:	mov    %r9d,%r14d
 39d9616:	mov    %ecx,%r9d
 39d9619:	shr    $0x6,%r8d
 39d961d:	and    $0x3f,%r9d
 39d9621:	cmp    %r10,%r8
 39d9624:	jae    39d9634 <executable_resolve_mixed+0x204>
 39d9626:	shrx   %rdx,(%rax,%r8,8),%r11
 39d962c:	cmp    $0x31,%r9d
 39d9630:	jae    39d963d <executable_resolve_mixed+0x20d>
 39d9632:	jmp    39d965e <executable_resolve_mixed+0x22e>
 39d9634:	xor    %r11d,%r11d
 39d9637:	cmp    $0x31,%r9d
 39d963b:	jb     39d965e <executable_resolve_mixed+0x22e>
 39d963d:	lea    0x1(%r8),%r12
 39d9641:	mov    %r11,%r13
 39d9644:	cmp    %r10,%r12
 39d9647:	jae    39d965b <executable_resolve_mixed+0x22b>
 39d9649:	neg    %r9b
 39d964c:	mov    %r13,%r11
 39d964f:	shlx   %r9,0x8(%rax,%r8,8),%rax
 39d9656:	or     %rax,%r11
 39d9659:	jmp    39d965e <executable_resolve_mixed+0x22e>
 39d965b:	mov    %r13,%r11
 39d965e:	and    %r14d,%r11d
 39d9661:	mov    %r14d,%r9d
 39d9664:	mov    0x18(%rsi),%eax
 39d9667:	mov    $0x1,%r8d
 39d966d:	mov    0xa0(%rdi),%r13
 39d9674:	mov    0xb8(%rdi),%r14
 39d967b:	mov    %r9d,0x4(%rsp)
 39d9680:	vpsubd %zmm2,%zmm0,%zmm0{%k1}
 39d9686:	mov    %r11,0x20(%rsp)
 39d968b:	mov    %r15d,0x10(%rsp)
 39d9690:	mov    %rdx,0x28(%rsp)
 39d9695:	sub    %rdx,%rax
 39d9698:	cmp    $0x10,%rax
 39d969c:	shlx   %eax,%r8d,%eax
 39d96a1:	mov    $0x0,%r8d
 39d96a7:	cmovae %r8d,%eax
 39d96ab:	andn   %r9d,%ebp,%r12d
 39d96b0:	mov    %rdi,%r9
 39d96b3:	mov    0x8(%rbx),%rdi
 39d96b7:	andn   %r15d,%eax,%r8d
 39d96bc:	mov    %r8d,0x14(%rsp)
 39d96c1:	mov    %eax,%r8d
 39d96c4:	and    %r15d,%r8d
 39d96c7:	mov    %r8d,%r10d
 39d96ca:	or     %r12d,%r10d
 39d96cd:	je     39d9896 <executable_resolve_mixed+0x466>
 39d96d3:	mov    0x98(%r9),%r10
 39d96da:	kmovd  %r12d,%k1
 39d96df:	mov    %rdx,%r11
 39d96e2:	vpbroadcastb -0x3549cab(%rip),%xmm4        # 48fa40 <lane_exit_refusal_path.prefix+0x3d70>
 39d96eb:	mov    0x90(%r9),%rdx
 39d96f2:	mov    %ebp,0x8(%rsp)
 39d96f6:	mov    %r9,0x18(%rsp)
 39d96fb:	vmovdqu8 (%r10,%r11,1),%xmm2{%k1}{z}
 39d9702:	vmovdqu8 (%rdx,%r11,1),%xmm3{%k1}{z}
 39d9709:	vpcmpeqb -0x3542043(%rip),%xmm2,%k0{%k1}        # 4976d0 <link_program_emit_worker.forms+0x898>
 39d9713:	kmovw  %k0,%r11d
 39d9717:	vpcmpeqb %xmm4,%xmm2,%k0
 39d971d:	andn   %r12d,%r11d,%edx
 39d9722:	and    0x20(%rsp),%edx
 39d9726:	kmovw  %k0,%ebp
 39d972a:	vptestnmb %xmm2,%xmm2,%k0
 39d9730:	vpandd -0x354194e(%rip){1to4},%xmm3,%xmm2        # 497dec <static_test_lane_counts+0xbc>
 39d973a:	kmovw  %k0,%r15d
 39d973e:	vpcmpeqb -0x3542058(%rip),%xmm2,%k0        # 4976f0 <link_program_emit_worker.forms+0x8b8>
 39d9748:	vpandd -0x3541962(%rip){1to4},%xmm3,%xmm2        # 497df0 <static_test_lane_counts+0xc0>
 39d9752:	mov    %edx,0x4c(%rsp)
 39d9756:	xor    %r12d,%edx
 39d9759:	andn   %edx,%eax,%eax
 39d975e:	mov    %eax,%r9d
 39d9761:	and    %r11d,%r9d
 39d9764:	and    %eax,%ebp
 39d9766:	and    %eax,%r15d
 39d9769:	andn   %r12d,%r9d,%r12d
 39d976e:	mov    %ebp,%edx
 39d9770:	xor    %r9d,%eax
 39d9773:	or     %r15d,%edx
 39d9776:	mov    %r15d,0x50(%rsp)
 39d977b:	mov    %r9d,0x48(%rsp)
 39d9780:	or     %r8d,%r12d
 39d9783:	kmovw  %k0,%r10d
 39d9787:	vpcmpeqb %xmm4,%xmm2,%k0{%k1}
 39d978d:	vpbroadcastd %edi,%zmm2
 39d9793:	andn   %eax,%edx,%eax
 39d9798:	not    %r12d
 39d979b:	kmovw  %k0,%r8d
 39d979f:	and    %r10d,%r15d
 39d97a2:	mov    %r10d,0x44(%rsp)
 39d97a7:	kmovd  %r12d,%k1
 39d97ac:	mov    %r8d,0x30(%rsp)
 39d97b1:	mov    %rdi,%r12
 39d97b4:	vmovdqa32 %zmm0,%zmm0{%k1}{z}
 39d97ba:	kmovd  %r9d,%k1
 39d97bf:	vpsubd %zmm2,%zmm0,%zmm0{%k1}
 39d97c5:	test   %r9d,%r9d
 39d97c8:	je     39d981c <executable_resolve_mixed+0x3ec>
 39d97ca:	vpbroadcastq -0x3542b94(%rip),%zmm4        # 496c40 <static_test_starved.starved+0x680>
 39d97d4:	lea    -0x80000000(%r12),%rdx
 39d97dc:	kmovd  %r9d,%k0
 39d97e1:	shr    $0x8,%r9d
 39d97e5:	vpbroadcastq %rdx,%zmm2
 39d97eb:	kmovd  %r9d,%k1
 39d97f0:	vpsubq %zmm2,%zmm1,%zmm1
 39d97f6:	vpsubq %zmm2,%zmm5,%zmm3
 39d97fc:	kunpckbw %k0,%k1,%k0
 39d9800:	vpcmpnleuq %zmm4,%zmm3,%k2
 39d9807:	vpcmpnleuq %zmm4,%zmm1,%k3
 39d980e:	kunpckbw %k2,%k3,%k2
 39d9812:	kandw  %k0,%k2,%k0
 39d9816:	kmovw  %k0,%edx
 39d981a:	or     %edx,%eax
 39d981c:	mov    0x30(%rsp),%edx
 39d9820:	mov    0x4(%rsp),%r9d
 39d9825:	mov    0x18(%rsp),%rdi
 39d982a:	mov    %r12d,%r8d
 39d982d:	neg    %r8d
 39d9830:	mov    %eax,0x34(%rsp)
 39d9834:	andn   %r15d,%edx,%edx
 39d9839:	kmovd  %edx,%k1
 39d983d:	vpbroadcastd %r8d,%zmm0{%k1}
 39d9843:	test   %ebp,%ebp
 39d9845:	jne    39d9b52 <executable_resolve_mixed+0x722>
 39d984b:	mov    0x20(%rsp),%r8
 39d9850:	mov    0x44(%rsp),%edx
 39d9854:	mov    %eax,%edi
 39d9856:	andn   0x50(%rsp),%edx,%edx
 39d985d:	or     %edx,%edi
 39d985f:	jne    39d9b94 <executable_resolve_mixed+0x764>
 39d9865:	mov    0x8(%rsp),%eax
 39d9869:	mov    0x30(%rsp),%edx
 39d986d:	or     %edx,0x10(%rsp)
 39d9871:	or     %r11d,%eax
 39d9874:	xor    %edx,%edx
 39d9876:	cmpb   $0x0,0x1(%rbx)
 39d987a:	cmove  %r11d,%edx
 39d987e:	or     0x14(%rsp),%ebp
 39d9882:	xor    0x4c(%rsp),%r9d
 39d9887:	or     0x48(%rsp),%ebp
 39d988b:	or     %r15d,%ebp
 39d988e:	mov    %ebp,0x14(%rsp)
 39d9892:	mov    %eax,%ebp
 39d9894:	jmp    39d98a5 <executable_resolve_mixed+0x475>
 39d9896:	mov    0x4(%rsp),%r9d
 39d989b:	mov    0x20(%rsp),%r8
 39d98a0:	mov    %rdi,%r12
 39d98a3:	xor    %edx,%edx
 39d98a5:	and    %r8d,%ebp
 39d98a8:	mov    %r9d,0x4(%rsp)
 39d98ad:	mov    %ebp,%eax
 39d98af:	or     0xd8(%rsp),%eax
 39d98b6:	je     39d9923 <executable_resolve_mixed+0x4f3>
 39d98b8:	mov    0x28(%rsp),%rdi
 39d98bd:	mov    0x98(%rsi),%r8
 39d98c4:	mov    0x318(%rsi),%r11
 39d98cb:	mov    0x10(%rsp),%r15d
 39d98d0:	mov    %ecx,%r10d
 39d98d3:	and    $0x3f,%r10d
 39d98d7:	mov    %edi,%r9d
 39d98da:	shr    $0x6,%r9d
 39d98de:	cmp    %r11,%r9
 39d98e1:	jae    39d9a36 <executable_resolve_mixed+0x606>
 39d98e7:	shrx   %rdi,(%r8,%r9,8),%rdi
 39d98ed:	cmp    $0x31,%r10d
 39d98f1:	jae    39d9a42 <executable_resolve_mixed+0x612>
 39d98f7:	mov    0x4(%rsp),%r9d
 39d98fc:	and    %edi,%eax
 39d98fe:	je     39d9a6d <executable_resolve_mixed+0x63d>
 39d9904:	mov    0x14(%rsp),%edi
 39d9908:	andn   %eax,%edi,%edi
 39d990d:	kmovd  %edi,%k1
 39d9911:	mov    0x28(%rsp),%rdi
 39d9916:	vmovdqu32 (%r14,%rdi,4),%zmm0{%k1}
 39d991d:	test   %edx,%edx
 39d991f:	jne    39d992e <executable_resolve_mixed+0x4fe>
 39d9921:	jmp    39d9954 <executable_resolve_mixed+0x524>
 39d9923:	mov    0x10(%rsp),%r15d
 39d9928:	xor    %eax,%eax
 39d992a:	test   %edx,%edx
 39d992c:	je     39d9954 <executable_resolve_mixed+0x524>
 39d992e:	mov    0xe0(%rsp),%rdi
 39d9936:	kmovd  %edx,%k1
 39d993a:	vpminsd (%rdi),%zmm0,%zmm1
 39d9940:	vmovdqa32 %zmm1,(%rdi){%k1}
 39d9946:	vpmaxsd 0x40(%rdi),%zmm0,%zmm1
 39d994d:	vmovdqa32 %zmm1,0x40(%rdi){%k1}
 39d9954:	mov    0x28(%rsp),%rdx
 39d9959:	kmovd  %r9d,%k1
 39d995e:	vmovdqu32 %zmm0,(%r14,%rdx,4){%k1}
 39d9965:	test   %eax,%eax
 39d9967:	je     39d99f8 <executable_resolve_mixed+0x5c8>
 39d996d:	mov    %eax,%edx
 39d996f:	jmp    39d99c0 <executable_resolve_mixed+0x590>
 39d9971:	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 39d9980:	mov    0x0(%r13,%r8,4),%r9d
 39d9985:	mov    %rdi,%r8
 39d9988:	sub    0x3d0(%rbx),%r8
 39d998f:	mov    0x4b0(%rbx),%r11d
 39d9996:	mov    0x1e0(%rsi),%r10
 39d999d:	sub    %edi,%r11d
 39d99a0:	blsr   %edx,%edx
 39d99a5:	movw   $0x25ff,(%r10,%r8,1)
 39d99ac:	lea    -0x6(%r11,%r9,8),%edi
 39d99b1:	mov    %edi,0x2(%r10,%r8,1)
 39d99b6:	movw   $0x9066,0x6(%r10,%r8,1)
 39d99be:	je     39d99f8 <executable_resolve_mixed+0x5c8>
 39d99c0:	xor    %r9d,%r9d
 39d99c3:	tzcnt  %edx,%r9d
 39d99c8:	mov    0xd8(%rsp),%r10d
 39d99d0:	lea    (%r9,%rcx,1),%r8d
 39d99d4:	mov    (%r14,%r8,4),%edi
 39d99d8:	bt     %r9d,%r10d
 39d99dc:	jae    39d9980 <executable_resolve_mixed+0x550>
 39d99de:	mov    %rdi,%r8
 39d99e1:	sub    0x3d0(%rbx),%r8
 39d99e8:	mov    %r8,%r9
 39d99eb:	shr    $0x3,%r9
 39d99ef:	add    0x1ce0(%rbx),%r9d
 39d99f6:	jmp    39d998f <executable_resolve_mixed+0x55f>
 39d99f8:	test   %eax,0xd8(%rsp)
 39d99ff:	je     39d9a9f <executable_resolve_mixed+0x66f>
 39d9a05:	mov    0x28(%rsp),%rdi
 39d9a0a:	mov    0x70(%rsi),%rdx
 39d9a0e:	mov    0x318(%rsi),%r10
 39d9a15:	mov    %ecx,%r9d
 39d9a18:	and    $0x3f,%r9d
 39d9a1c:	mov    %edi,%r8d
 39d9a1f:	shr    $0x6,%r8d
 39d9a23:	cmp    %r10,%r8
 39d9a26:	jae    39d9a7c <executable_resolve_mixed+0x64c>
 39d9a28:	shrx   %rdi,(%rdx,%r8,8),%rdi
 39d9a2e:	cmp    $0x31,%r9d
 39d9a32:	jae    39d9a84 <executable_resolve_mixed+0x654>
 39d9a34:	jmp    39d9a9a <executable_resolve_mixed+0x66a>
 39d9a36:	xor    %edi,%edi
 39d9a38:	cmp    $0x31,%r10d
 39d9a3c:	jb     39d98f7 <executable_resolve_mixed+0x4c7>
 39d9a42:	mov    %ebp,0x8(%rsp)
 39d9a46:	lea    0x1(%r9),%rbp
 39d9a4a:	cmp    %r11,%rbp
 39d9a4d:	jae    39d9a5c <executable_resolve_mixed+0x62c>
 39d9a4f:	neg    %r10b
 39d9a52:	shlx   %r10,0x8(%r8,%r9,8),%r8
 39d9a59:	or     %r8,%rdi
 39d9a5c:	mov    0x8(%rsp),%ebp
 39d9a60:	mov    0x4(%rsp),%r9d
 39d9a65:	and    %edi,%eax
 39d9a67:	jne    39d9904 <executable_resolve_mixed+0x4d4>
 39d9a6d:	xor    %eax,%eax
 39d9a6f:	test   %edx,%edx
 39d9a71:	jne    39d992e <executable_resolve_mixed+0x4fe>
 39d9a77:	jmp    39d9954 <executable_resolve_mixed+0x524>
 39d9a7c:	xor    %edi,%edi
 39d9a7e:	cmp    $0x31,%r9d
 39d9a82:	jb     39d9a9a <executable_resolve_mixed+0x66a>
 39d9a84:	lea    0x1(%r8),%r11
 39d9a88:	cmp    %r10,%r11
 39d9a8b:	jae    39d9a9a <executable_resolve_mixed+0x66a>
 39d9a8d:	neg    %r9b
 39d9a90:	shlx   %r9,0x8(%rdx,%r8,8),%rdx
 39d9a97:	or     %rdx,%rdi
 39d9a9a:	andn   %eax,%edi,%eax
 39d9a9f:	andn   0xd8(%rsp),%eax,%eax
 39d9aa9:	mov    0x4(%rsp),%edx
 39d9aad:	not    %eax
 39d9aaf:	andn   %eax,%ebp,%eax
 39d9ab4:	and    %edx,%eax
 39d9ab6:	cmpb   $0x2,0x13(%rsi)
 39d9aba:	kmovd  %eax,%k1
 39d9abe:	mov    0x28(%rsp),%rax
 39d9ac3:	vmovdqu32 0x0(%r13,%rax,4),%zmm0{%k1}{z}
 39d9acb:	vptestmd %zmm0,%zmm0,%k0{%k1}
 39d9ad1:	kmovw  %k0,%eax
 39d9ad5:	jne    39d9ae4 <executable_resolve_mixed+0x6b4>
 39d9ad7:	mov    0x990(%rbx),%rdx
 39d9ade:	test   %eax,%eax
 39d9ae0:	jne    39d9b35 <executable_resolve_mixed+0x705>
 39d9ae2:	jmp    39d9aea <executable_resolve_mixed+0x6ba>
 39d9ae4:	xor    %edx,%edx
 39d9ae6:	test   %eax,%eax
 39d9ae8:	jne    39d9b35 <executable_resolve_mixed+0x705>
 39d9aea:	add    $0x98,%rsp
 39d9af1:	pop    %rbx
 39d9af2:	pop    %r12
 39d9af4:	pop    %r13
 39d9af6:	pop    %r14
 39d9af8:	pop    %r15
 39d9afa:	pop    %rbp
 39d9afb:	vzeroupper
 39d9afe:	ret
 39d9aff:	nop
 39d9b00:	mov    (%r9,%rdi,8),%r9
 39d9b04:	movslq (%r14,%rdi,4),%r10
 39d9b08:	mov    0x0(%r13,%rdi,4),%edi
 39d9b0d:	lea    (%rdx,%r10,1),%r11
 39d9b11:	add    %r12,%r10
 39d9b14:	test   %r9,%r9
 39d9b17:	cmovne %r9,%r10
 39d9b1b:	mov    0x340(%rsi),%r9
 39d9b22:	bt     %r8d,%r15d
 39d9b26:	cmovb  %r11,%r10
 39d9b2a:	blsr   %eax,%eax
 39d9b2f:	mov    %r10,(%r9,%rdi,8)
 39d9b33:	je     39d9aea <executable_resolve_mixed+0x6ba>
 39d9b35:	mov    0x348(%rsi),%r9
 39d9b3c:	xor    %r8d,%r8d
 39d9b3f:	tzcnt  %eax,%r8d
 39d9b44:	lea    (%r8,%rcx,1),%edi
 39d9b48:	test   %r9,%r9
 39d9b4b:	jne    39d9b00 <executable_resolve_mixed+0x6d0>
 39d9b4d:	xor    %r9d,%r9d
 39d9b50:	jmp    39d9b04 <executable_resolve_mixed+0x6d4>
 39d9b52:	lea    0x34(%rsp),%r8
 39d9b57:	mov    %rsi,0x18(%rsp)
 39d9b5c:	mov    %rbx,%rsi
 39d9b5f:	mov    %ecx,%edx
 39d9b61:	mov    %rcx,0x38(%rsp)
 39d9b66:	mov    %ebp,%ecx
 39d9b68:	mov    %r11d,0xc(%rsp)
 39d9b6d:	call   39d9beb <executable_resolve_named>
 39d9b72:	mov    0xc(%rsp),%r11d
 39d9b77:	mov    0x20(%rsp),%r8
 39d9b7c:	mov    0x4(%rsp),%r9d
 39d9b81:	mov    0x18(%rsp),%rsi
 39d9b86:	mov    0x38(%rsp),%rcx
 39d9b8b:	mov    0x34(%rsp),%eax
 39d9b8f:	jmp    39d9850 <executable_resolve_mixed+0x420>
 39d9b94:	mov    0xe8(%rsp),%rdi
 39d9b9c:	mov    %rsi,0x18(%rsp)
 39d9ba1:	mov    %ecx,%esi
 39d9ba3:	mov    %rcx,0x38(%rsp)
 39d9ba8:	mov    %eax,%ecx
 39d9baa:	vmovdqu64 %zmm0,0x50(%rsp)
 39d9bb5:	mov    %r11d,0xc(%rsp)
 39d9bba:	vzeroupper
 39d9bbd:	call   39d9c83 <executable_resolve_refuse>
 39d9bc2:	vmovdqu64 0x50(%rsp),%zmm0
 39d9bcd:	mov    0xc(%rsp),%r11d
 39d9bd2:	mov    0x20(%rsp),%r8
 39d9bd7:	mov    0x4(%rsp),%r9d
 39d9bdc:	mov    0x18(%rsp),%rsi
 39d9be1:	mov    0x38(%rsp),%rcx
 39d9be6:	jmp    39d9865 <executable_resolve_mixed+0x435>

Disassembly of section .init:

Disassembly of section .fini:

Disassembly of section .iplt:
