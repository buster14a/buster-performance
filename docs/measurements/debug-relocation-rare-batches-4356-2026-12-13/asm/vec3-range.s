0000000003c1a740 <foreign_debug_check_vector_range>:
 3c1a740:	push   %rbp
 3c1a741:	push   %r15
 3c1a743:	push   %r14
 3c1a745:	push   %r13
 3c1a747:	push   %r12
 3c1a749:	push   %rbx
 3c1a74a:	sub    $0xb8,%rsp
 3c1a751:	vpxor  %xmm0,%xmm0,%xmm0
 3c1a755:	vmovdqu %ymm0,0x10(%rdi)
 3c1a75a:	vmovdqu %ymm0,(%rdi)
 3c1a75e:	mov    %rdx,%r14
 3c1a761:	mov    %r8,%r12
 3c1a764:	mov    %rdi,%rbx
 3c1a767:	mov    %rsi,%r15
 3c1a76a:	mov    (%rsi),%rdx
 3c1a76d:	mov    0xc(%rsi),%eax
 3c1a770:	mov    0x38(%rdx),%rdi
 3c1a774:	mov    0x48(%rdx),%r8
 3c1a778:	mov    %rax,%r9
 3c1a77b:	mov    %rdx,0x60(%rsp)
 3c1a780:	shl    $0x6,%r9
 3c1a784:	movabs $0xaaaaaaaaaaaaaaab,%rdx
 3c1a78e:	add    %rdi,%r8
 3c1a791:	mov    0x18(%r9,%r8,1),%rsi
 3c1a796:	mov    0x4(%r9,%r8,1),%r10d
 3c1a79b:	mulx   0x20(%r9,%r8,1),%rbp,%rbp
 3c1a7a2:	add    %rsi,%rdi
 3c1a7a5:	mov    %rdi,%rdx
 3c1a7a8:	shr    $0x4,%rbp
 3c1a7ac:	cmp    %rbp,%rcx
 3c1a7af:	cmovb  %rcx,%rbp
 3c1a7b3:	xor    %ecx,%ecx
 3c1a7b5:	cmp    $0x8,%r10d
 3c1a7b9:	cmove  %rcx,%rdx
 3c1a7bd:	cmove  %rcx,%rbp
 3c1a7c1:	mov    %rdx,0x80(%rsp)
 3c1a7c9:	cmp    %rbp,%r14
 3c1a7cc:	jae    3c1b222 <foreign_debug_check_vector_range+0xae2>
 3c1a7d2:	mov    0x60(%rsp),%rcx
 3c1a7d7:	cmpl   $0x0,0x80(%rcx)
 3c1a7de:	je     3c1b1c1 <foreign_debug_check_vector_range+0xa81>
 3c1a7e4:	mov    (%r12),%rax
 3c1a7e8:	mov    0x8(%r12),%rcx
 3c1a7ed:	mov    $0xff,%r10d
 3c1a7f3:	mov    $0xffffffffffffffff,%r13
 3c1a7fa:	movq   $0x0,0x18(%rsp)
 3c1a803:	movq   $0x0,0x48(%rsp)
 3c1a80c:	movq   $0x0,0x50(%rsp)
 3c1a815:	movq   $0x0,0x40(%rsp)
 3c1a81e:	movl   $0x0,0xc(%rsp)
 3c1a826:	movq   $0x0,0x58(%rsp)
 3c1a82f:	movl   $0x0,0x24(%rsp)
 3c1a837:	movq   $0x0,0x68(%rsp)
 3c1a840:	movq   $0x0,0x30(%rsp)
 3c1a849:	movq   $0x0,0x10(%rsp)
 3c1a852:	movq   $0x0,0x28(%rsp)
 3c1a85b:	mov    %r15,0x38(%rsp)
 3c1a860:	mov    0x80(%rsp),%rsi
 3c1a868:	lea    (%r14,%r14,2),%rdx
 3c1a86c:	mov    %rbp,%rdi
 3c1a86f:	sub    %r14,%rdi
 3c1a872:	mov    $0x8,%r8d
 3c1a878:	lea    (%rsi,%rdx,8),%rdx
 3c1a87c:	cmp    $0x8,%rdi
 3c1a880:	cmovb  %rdi,%r8
 3c1a884:	jb     3c1a940 <foreign_debug_check_vector_range+0x200>
 3c1a88a:	vmovdqu64 (%rdx),%zmm3
 3c1a890:	vmovdqu64 0x40(%rdx),%zmm2
 3c1a897:	vmovdqa64 -0x37c50a1(%rip),%zmm1        # 455800 <link_test_kinds.counts+0x5520>
 3c1a8a1:	vmovdqu64 0x80(%rdx),%zmm4
 3c1a8a8:	vmovdqa64 -0x37c5032(%rip),%zmm5        # 455880 <link_test_kinds.counts+0x55a0>
 3c1a8b2:	vmovdqa64 -0x37c4ffc(%rip),%zmm6        # 4558c0 <link_test_kinds.counts+0x55e0>
 3c1a8bc:	vmovdqa64 %zmm3,%zmm0
 3c1a8c2:	vpermt2q %zmm2,%zmm1,%zmm0
 3c1a8c8:	vmovdqa64 -0x37c5092(%rip),%zmm1        # 455840 <link_test_kinds.counts+0x5560>
 3c1a8d2:	vpermt2q %zmm4,%zmm1,%zmm0
 3c1a8d8:	vmovdqa64 %zmm3,%zmm1
 3c1a8de:	vpermt2q %zmm2,%zmm5,%zmm1
 3c1a8e4:	vpbroadcastq 0x8(%rdx),%zmm5
 3c1a8eb:	vpermt2q %zmm4,%zmm6,%zmm1
 3c1a8f1:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1a8f8:	kortestw %k0,%k0
 3c1a8fc:	jne    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1a902:	mov    (%rdx),%rsi
 3c1a905:	mov    0x8(%rdx),%r9
 3c1a909:	mov    0xa8(%rdx),%r11
 3c1a910:	cmp    %r13,%r9
 3c1a913:	jne    3c1aa68 <foreign_debug_check_vector_range+0x328>
 3c1a919:	testb  $0x1,0xc(%rsp)
 3c1a91e:	je     3c1abf0 <foreign_debug_check_vector_range+0x4b0>
 3c1a924:	mov    %rsi,0x78(%rsp)
 3c1a929:	mov    0x10(%r15),%rdi
 3c1a92d:	testb  $0x1,0x10(%rsp)
 3c1a932:	jne    3c1ac7b <foreign_debug_check_vector_range+0x53b>
 3c1a938:	jmp    3c1ae46 <foreign_debug_check_vector_range+0x706>
 3c1a93d:	nopl   (%rax)
 3c1a940:	lea    (%r8,%r8,2),%esi
 3c1a944:	vpxor  %xmm4,%xmm4,%xmm4
 3c1a948:	cmp    $0x3,%rdi
 3c1a94c:	jb     3c1a980 <foreign_debug_check_vector_range+0x240>
 3c1a94e:	lea    -0x8(%rsi),%r9d
 3c1a952:	bzhi   %r9d,%r10d,%r9d
 3c1a957:	kmovd  %r9d,%k1
 3c1a95c:	vmovdqu64 0x40(%rdx),%zmm2{%k1}{z}
 3c1a963:	cmp    $0x6,%rdi
 3c1a967:	jb     3c1a984 <foreign_debug_check_vector_range+0x244>
 3c1a969:	lea    -0x10(%rsi),%edi
 3c1a96c:	bzhi   %edi,%r10d,%edi
 3c1a971:	kmovd  %edi,%k1
 3c1a975:	vmovdqu64 0x80(%rdx),%zmm4{%k1}{z}
 3c1a97c:	jmp    3c1a984 <foreign_debug_check_vector_range+0x244>
 3c1a97e:	xchg   %ax,%ax
 3c1a980:	vpxor  %xmm2,%xmm2,%xmm2
 3c1a984:	bzhi   %esi,%r10d,%esi
 3c1a989:	vmovdqa64 -0x37c5193(%rip),%zmm1        # 455800 <link_test_kinds.counts+0x5520>
 3c1a993:	vmovdqa64 -0x37c511d(%rip),%zmm5        # 455880 <link_test_kinds.counts+0x55a0>
 3c1a99d:	vmovdqa64 -0x37c50e7(%rip),%zmm6        # 4558c0 <link_test_kinds.counts+0x55e0>
 3c1a9a7:	kmovd  %esi,%k1
 3c1a9ab:	vmovdqu64 (%rdx),%zmm3{%k1}{z}
 3c1a9b1:	vmovdqa64 %zmm3,%zmm0
 3c1a9b7:	vpermt2q %zmm2,%zmm1,%zmm0
 3c1a9bd:	vmovdqa64 -0x37c5187(%rip),%zmm1        # 455840 <link_test_kinds.counts+0x5560>
 3c1a9c7:	vpermt2q %zmm4,%zmm1,%zmm0
 3c1a9cd:	vmovdqa64 %zmm3,%zmm1
 3c1a9d3:	vpermt2q %zmm2,%zmm5,%zmm1
 3c1a9d9:	vpermt2q %zmm4,%zmm6,%zmm1
 3c1a9df:	vmovdqa64 -0x37c50e9(%rip),%zmm5        # 455900 <link_test_kinds.counts+0x5620>
 3c1a9e9:	lea    0x88(%rsp),%rdi
 3c1a9f1:	mov    %rax,(%r12)
 3c1a9f5:	mov    %rcx,0x8(%r12)
 3c1a9fa:	mov    %r15,%rsi
 3c1a9fd:	mov    %r14,%rcx
 3c1aa00:	mov    %r12,%r9
 3c1aa03:	vpermt2q %zmm3,%zmm5,%zmm2
 3c1aa09:	vmovdqa64 -0x37c50d3(%rip),%zmm5        # 455940 <link_test_kinds.counts+0x5660>
 3c1aa13:	vpermt2q %zmm4,%zmm5,%zmm2
 3c1aa19:	call   3c1b240 <foreign_debug_check_mixed_batch>
 3c1aa1e:	vmovdqu 0x98(%rsp),%ymm1
 3c1aa27:	vmovdqu 0x88(%rsp),%ymm0
 3c1aa30:	mov    $0xff,%r10d
 3c1aa36:	vmovdqu %ymm1,0x10(%rbx)
 3c1aa3b:	vmovdqu %ymm0,(%rbx)
 3c1aa3f:	cmpl   $0x0,(%rbx)
 3c1aa42:	mov    (%r12),%rax
 3c1aa46:	mov    0x8(%r12),%rcx
 3c1aa4b:	sete   %dl
 3c1aa4e:	test   %dl,%dl
 3c1aa50:	je     3c1b1b6 <foreign_debug_check_vector_range+0xa76>
 3c1aa56:	add    $0x8,%r14
 3c1aa5a:	cmp    %rbp,%r14
 3c1aa5d:	jb     3c1a860 <foreign_debug_check_vector_range+0x120>
 3c1aa63:	jmp    3c1b1b6 <foreign_debug_check_vector_range+0xa76>
 3c1aa68:	mov    %r11,0x70(%rsp)
 3c1aa6d:	mov    %r9,%r11
 3c1aa70:	shr    $0x20,%r11
 3c1aa74:	cmp    $0x15,%r9d
 3c1aa78:	mov    %rsi,0x78(%rsp)
 3c1aa7d:	mov    %r9d,%r10d
 3c1aa80:	sete   %sil
 3c1aa84:	and    $0xffffffef,%r10d
 3c1aa88:	xor    %edi,%edi
 3c1aa8a:	cmp    $0x1,%r10d
 3c1aa8e:	mov    %rsi,0x68(%rsp)
 3c1aa93:	sete   %r13b
 3c1aa97:	test   %r11,%r11
 3c1aa9a:	setne  %r10b
 3c1aa9e:	mov    %r10,0x58(%rsp)
 3c1aaa3:	je     3c1aabd <foreign_debug_check_vector_range+0x37d>
 3c1aaa5:	mov    0x60(%rsp),%r10
 3c1aaaa:	cmp    0x80(%r10),%r11d
 3c1aab1:	jae    3c1aabd <foreign_debug_check_vector_range+0x37d>
 3c1aab3:	mov    0x20(%r15),%rsi
 3c1aab7:	mov    (%rsi,%r11,8),%r10
 3c1aabb:	jmp    3c1aac0 <foreign_debug_check_vector_range+0x380>
 3c1aabd:	xor    %r10d,%r10d
 3c1aac0:	mov    %r13b,%dil
 3c1aac3:	test   %r11,%r11
 3c1aac6:	mov    %r13d,0x24(%rsp)
 3c1aacb:	movl   $0x0,0xc(%rsp)
 3c1aad3:	lea    0x4(,%rdi,4),%rsi
 3c1aadb:	mov    %r10,%rdi
 3c1aade:	mov    %rsi,0x18(%rsp)
 3c1aae3:	setne  %sil
 3c1aae7:	shr    $0x3d,%rdi
 3c1aaeb:	cmp    $0x1,%rdi
 3c1aaef:	sete   %r13b
 3c1aaf3:	and    %sil,%r13b
 3c1aaf6:	cmp    $0x3,%rdi
 3c1aafa:	mov    %r13,0x30(%rsp)
 3c1aaff:	sete   %r13b
 3c1ab03:	and    %sil,%r13b
 3c1ab06:	mov    %r13,0x10(%rsp)
 3c1ab0b:	cmp    $0x15,%r9d
 3c1ab0f:	ja     3c1ac12 <foreign_debug_check_vector_range+0x4d2>
 3c1ab15:	mov    $0x220402,%esi
 3c1ab1a:	bt     %r9d,%esi
 3c1ab1e:	jae    3c1ac12 <foreign_debug_check_vector_range+0x4d2>
 3c1ab24:	mov    0x60(%rsp),%r13
 3c1ab29:	test   %r11,%r11
 3c1ab2c:	setne  %sil
 3c1ab30:	cmp    $0x4,%rdi
 3c1ab34:	sete   %dil
 3c1ab38:	mov    0x80(%r13),%r13d
 3c1ab3f:	cmp    %r13,%r11
 3c1ab42:	jae    3c1abfd <foreign_debug_check_vector_range+0x4bd>
 3c1ab48:	and    %dil,%sil
 3c1ab4b:	jne    3c1abfd <foreign_debug_check_vector_range+0x4bd>
 3c1ab51:	mov    %r9d,%esi
 3c1ab54:	or     $0x4,%esi
 3c1ab57:	cmp    $0x15,%esi
 3c1ab5a:	jne    3c1ac1a <foreign_debug_check_vector_range+0x4da>
 3c1ab60:	mov    0x30(%rsp),%rsi
 3c1ab65:	mov    0x10(%rsp),%r11
 3c1ab6a:	mov    0x38(%rsp),%r15
 3c1ab6f:	mov    %esi,%edi
 3c1ab71:	or     %r11b,%dil
 3c1ab74:	xor    $0x1,%dil
 3c1ab78:	mov    %edi,%esi
 3c1ab7a:	and    %r11b,%sil
 3c1ab7d:	test   $0x1,%sil
 3c1ab81:	je     3c1ac36 <foreign_debug_check_vector_range+0x4f6>
 3c1ab87:	mov    %r10,%rsi
 3c1ab8a:	shr    $0x3c,%rsi
 3c1ab8e:	mov    %r10d,%edi
 3c1ab91:	mov    %rdi,0x50(%rsp)
 3c1ab96:	mov    0x30(%r15),%rdi
 3c1ab9a:	mov    0x70(%rsp),%r11
 3c1ab9f:	mov    %r9,%r13
 3c1aba2:	and    $0x1,%esi
 3c1aba5:	mov    %rsi,0x28(%rsp)
 3c1abaa:	mov    $0x1c20,%esi
 3c1abaf:	bextr  %rsi,%r10,%rsi
 3c1abb4:	mov    $0xff,%r10d
 3c1abba:	lea    (%rsi,%rsi,4),%rsi
 3c1abbe:	shl    $0x4,%rsi
 3c1abc2:	mov    0x10(%rdi,%rsi,1),%rsi
 3c1abc7:	mov    %rsi,0x48(%rsp)
 3c1abcc:	mov    $0x1,%sil
 3c1abcf:	mov    %rsi,0x58(%rsp)
 3c1abd4:	mov    $0x1,%sil
 3c1abd7:	mov    %rsi,0x10(%rsp)
 3c1abdc:	mov    0x10(%r15),%rdi
 3c1abe0:	testb  $0x1,0x10(%rsp)
 3c1abe5:	jne    3c1ac7b <foreign_debug_check_vector_range+0x53b>
 3c1abeb:	jmp    3c1ae46 <foreign_debug_check_vector_range+0x706>
 3c1abf0:	movl   $0x0,0xc(%rsp)
 3c1abf8:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1abfd:	mov    0x38(%rsp),%r15
 3c1ac02:	movl   $0x0,0xc(%rsp)
 3c1ac0a:	mov    %r9,%r13
 3c1ac0d:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1ac12:	mov    %r9,%r13
 3c1ac15:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1ac1a:	mov    0x38(%rsp),%r15
 3c1ac1f:	mov    0x10(%rsp),%r11
 3c1ac24:	mov    $0x1,%dil
 3c1ac27:	mov    %edi,%esi
 3c1ac29:	and    %r11b,%sil
 3c1ac2c:	test   $0x1,%sil
 3c1ac30:	jne    3c1ab87 <foreign_debug_check_vector_range+0x447>
 3c1ac36:	mov    $0x3d,%sil
 3c1ac39:	and    $0x1,%dil
 3c1ac3d:	mov    0x40(%rsp),%r11
 3c1ac42:	bzhi   %rsi,%r10,%rsi
 3c1ac47:	test   %dil,0x30(%rsp)
 3c1ac4c:	cmovne %rsi,%r11
 3c1ac50:	mov    %r11,0x40(%rsp)
 3c1ac55:	mov    0x70(%rsp),%r11
 3c1ac5a:	test   %dil,%dil
 3c1ac5d:	je     3c1b092 <foreign_debug_check_vector_range+0x952>
 3c1ac63:	mov    %r9,%r13
 3c1ac66:	mov    $0xff,%r10d
 3c1ac6c:	mov    0x10(%r15),%rdi
 3c1ac70:	testb  $0x1,0x10(%rsp)
 3c1ac75:	je     3c1ae46 <foreign_debug_check_vector_range+0x706>
 3c1ac7b:	testb  $0x1,0x28(%rsp)
 3c1ac80:	jne    3c1ae46 <foreign_debug_check_vector_range+0x706>
 3c1ac86:	mov    %rdi,%rsi
 3c1ac89:	sub    0x18(%rsp),%rsi
 3c1ac8e:	jb     3c1ae46 <foreign_debug_check_vector_range+0x706>
 3c1ac94:	vmovdqa64 -0x37c539e(%rip),%zmm9        # 455900 <link_test_kinds.counts+0x5620>
 3c1ac9e:	vpbroadcastq %rsi,%zmm6
 3c1aca4:	mov    0x18(%rsp),%rsi
 3c1aca9:	vmovdqa64 %zmm2,%zmm10
 3c1acaf:	mov    0x50(%rsp),%rdi
 3c1acb4:	cmp    $0xffffffffffffffff,%rcx
 3c1acb8:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1acbf:	vpbroadcastq %rsi,%zmm7
 3c1acc5:	mov    0x48(%rsp),%rsi
 3c1acca:	vpermt2q %zmm3,%zmm9,%zmm10
 3c1acd0:	vpbroadcastq %rsi,%zmm8
 3c1acd6:	setne  %sil
 3c1acda:	test   %rdi,%rdi
 3c1acdd:	je     3c1aeec <foreign_debug_check_vector_range+0x7ac>
 3c1ace3:	vmovdqa64 -0x37c53ad(%rip),%zmm11        # 455940 <link_test_kinds.counts+0x5660>
 3c1aced:	vpbroadcastq %rdi,%zmm9
 3c1acf3:	vpermt2q %zmm4,%zmm11,%zmm10
 3c1acf9:	vpaddq %zmm9,%zmm10,%zmm10
 3c1acff:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1ad06:	kortestb %k1,%k0
 3c1ad0a:	jne    3c1b03a <foreign_debug_check_vector_range+0x8fa>
 3c1ad10:	vmovq  %xmm3,%rdi
 3c1ad15:	cmp    $0xffffffffffffffff,%rax
 3c1ad19:	je     3c1ae3e <foreign_debug_check_vector_range+0x6fe>
 3c1ad1f:	vpaddq %zmm7,%zmm0,%zmm1
 3c1ad25:	valignq $0x1,%zmm0,%zmm0,%zmm0
 3c1ad2c:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1ad33:	kmovd  %k0,%r9d
 3c1ad37:	and    $0x7f,%r9b
 3c1ad3b:	cmp    $0x7f,%r9b
 3c1ad3f:	sete   %r9b
 3c1ad43:	cmp    %rcx,%rdi
 3c1ad46:	lea    0x10(%r14),%rdi
 3c1ad4a:	setae  %cl
 3c1ad4d:	and    %cl,%sil
 3c1ad50:	mov    0xa8(%rdx),%rcx
 3c1ad57:	add    0x18(%rsp),%rcx
 3c1ad5c:	and    %r9b,%sil
 3c1ad5f:	cmp    %rbp,%rdi
 3c1ad62:	ja     3c1b065 <foreign_debug_check_vector_range+0x925>
 3c1ad68:	lea    0x30(%r14),%rdi
 3c1ad6c:	cmp    %rbp,%rdi
 3c1ad6f:	ja     3c1ad78 <foreign_debug_check_vector_range+0x638>
 3c1ad71:	prefetcht0 0x3c0(%rdx)
 3c1ad78:	vmovdqu64 0xc0(%rdx),%zmm3
 3c1ad7f:	vmovdqu64 0x100(%rdx),%zmm2
 3c1ad86:	vmovdqa64 -0x37c5510(%rip),%zmm0        # 455880 <link_test_kinds.counts+0x55a0>
 3c1ad90:	vmovdqu64 0x140(%rdx),%zmm4
 3c1ad97:	vmovdqa64 -0x37c54e1(%rip),%zmm10        # 4558c0 <link_test_kinds.counts+0x55e0>
 3c1ada1:	vmovdqa64 %zmm3,%zmm1
 3c1ada7:	vpermt2q %zmm2,%zmm0,%zmm1
 3c1adad:	vpermt2q %zmm4,%zmm10,%zmm1
 3c1adb3:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1adba:	kortestw %k0,%k0
 3c1adbe:	jne    3c1b065 <foreign_debug_check_vector_range+0x925>
 3c1adc4:	vmovdqa64 -0x37c55ce(%rip),%zmm10        # 455800 <link_test_kinds.counts+0x5520>
 3c1adce:	vmovdqa64 -0x37c5598(%rip),%zmm11        # 455840 <link_test_kinds.counts+0x5560>
 3c1add8:	vmovdqa64 %zmm3,%zmm0
 3c1adde:	vmovdqa64 -0x37c54a8(%rip),%zmm12        # 455940 <link_test_kinds.counts+0x5660>
 3c1ade8:	vmovdqa64 %zmm2,%zmm13
 3c1adee:	add    $0xc0,%rdx
 3c1adf5:	add    $0x8,%r14
 3c1adf9:	vpermt2q %zmm2,%zmm10,%zmm0
 3c1adff:	vpermt2q %zmm4,%zmm11,%zmm0
 3c1ae05:	vmovdqa64 -0x37c550f(%rip),%zmm11        # 455900 <link_test_kinds.counts+0x5620>
 3c1ae0f:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1ae16:	vpermt2q %zmm3,%zmm11,%zmm13
 3c1ae1c:	vpermt2q %zmm4,%zmm12,%zmm13
 3c1ae22:	vpaddq %zmm9,%zmm13,%zmm10
 3c1ae28:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1ae2f:	kortestb %k1,%k0
 3c1ae33:	je     3c1ad10 <foreign_debug_check_vector_range+0x5d0>
 3c1ae39:	jmp    3c1b03a <foreign_debug_check_vector_range+0x8fa>
 3c1ae3e:	mov    %rdi,%rax
 3c1ae41:	jmp    3c1ad1f <foreign_debug_check_vector_range+0x5df>
 3c1ae46:	sub    0x18(%rsp),%rdi
 3c1ae4b:	mov    $0x1,%sil
 3c1ae4e:	mov    %esi,0xc(%rsp)
 3c1ae52:	jb     3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1ae58:	vpbroadcastq %rdi,%zmm5
 3c1ae5e:	mov    0x10(%rsp),%rdi
 3c1ae63:	not    %dil
 3c1ae66:	vpcmpnleuq %zmm5,%zmm0,%k0
 3c1ae6d:	kortestb %k0,%k0
 3c1ae71:	setne  %sil
 3c1ae75:	or     %sil,%dil
 3c1ae78:	test   $0x1,%dil
 3c1ae7c:	jne    3c1b0a2 <foreign_debug_check_vector_range+0x962>
 3c1ae82:	testb  $0x1,0x28(%rsp)
 3c1ae87:	vpxor  %xmm5,%xmm5,%xmm5
 3c1ae8b:	jne    3c1aeb3 <foreign_debug_check_vector_range+0x773>
 3c1ae8d:	vmovdqa64 -0x37c5597(%rip),%zmm6        # 455900 <link_test_kinds.counts+0x5620>
 3c1ae97:	vmovdqa64 -0x37c5561(%rip),%zmm7        # 455940 <link_test_kinds.counts+0x5660>
 3c1aea1:	vmovdqa64 %zmm2,%zmm5
 3c1aea7:	vpermt2q %zmm3,%zmm6,%zmm5
 3c1aead:	vpermt2q %zmm4,%zmm7,%zmm5
 3c1aeb3:	mov    0x50(%rsp),%rsi
 3c1aeb8:	vpbroadcastq %rsi,%zmm6
 3c1aebe:	mov    0x48(%rsp),%rsi
 3c1aec3:	vpaddq %zmm5,%zmm6,%zmm5
 3c1aec9:	vpbroadcastq %rsi,%zmm6
 3c1aecf:	mov    $0x1,%sil
 3c1aed2:	vpcmpnleuq %zmm6,%zmm5,%k0
 3c1aed9:	mov    %esi,0xc(%rsp)
 3c1aedd:	kortestb %k0,%k0
 3c1aee1:	jne    3c1b058 <foreign_debug_check_vector_range+0x918>
 3c1aee7:	jmp    3c1b14b <foreign_debug_check_vector_range+0xa0b>
 3c1aeec:	vmovdqa64 -0x37c55b6(%rip),%zmm9        # 455940 <link_test_kinds.counts+0x5660>
 3c1aef6:	vpermt2q %zmm4,%zmm9,%zmm10
 3c1aefc:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1af03:	kortestb %k1,%k0
 3c1af07:	jne    3c1b03a <foreign_debug_check_vector_range+0x8fa>
 3c1af0d:	vmovq  %xmm3,%rdi
 3c1af12:	cmp    $0xffffffffffffffff,%rax
 3c1af16:	je     3c1b032 <foreign_debug_check_vector_range+0x8f2>
 3c1af1c:	vpaddq %zmm7,%zmm0,%zmm1
 3c1af22:	valignq $0x1,%zmm0,%zmm0,%zmm0
 3c1af29:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1af30:	kmovd  %k0,%r9d
 3c1af34:	and    $0x7f,%r9b
 3c1af38:	cmp    $0x7f,%r9b
 3c1af3c:	sete   %r9b
 3c1af40:	cmp    %rcx,%rdi
 3c1af43:	lea    0x10(%r14),%rdi
 3c1af47:	setae  %cl
 3c1af4a:	and    %cl,%sil
 3c1af4d:	mov    0xa8(%rdx),%rcx
 3c1af54:	add    0x18(%rsp),%rcx
 3c1af59:	and    %r9b,%sil
 3c1af5c:	cmp    %rbp,%rdi
 3c1af5f:	ja     3c1b065 <foreign_debug_check_vector_range+0x925>
 3c1af65:	lea    0x30(%r14),%rdi
 3c1af69:	cmp    %rbp,%rdi
 3c1af6c:	ja     3c1af75 <foreign_debug_check_vector_range+0x835>
 3c1af6e:	prefetcht0 0x3c0(%rdx)
 3c1af75:	vmovdqu64 0xc0(%rdx),%zmm3
 3c1af7c:	vmovdqu64 0x100(%rdx),%zmm2
 3c1af83:	vmovdqa64 -0x37c570d(%rip),%zmm0        # 455880 <link_test_kinds.counts+0x55a0>
 3c1af8d:	vmovdqu64 0x140(%rdx),%zmm4
 3c1af94:	vmovdqa64 -0x37c56de(%rip),%zmm9        # 4558c0 <link_test_kinds.counts+0x55e0>
 3c1af9e:	vmovdqa64 %zmm3,%zmm1
 3c1afa4:	vpermt2q %zmm2,%zmm0,%zmm1
 3c1afaa:	vpermt2q %zmm4,%zmm9,%zmm1
 3c1afb0:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1afb7:	kortestw %k0,%k0
 3c1afbb:	jne    3c1b065 <foreign_debug_check_vector_range+0x925>
 3c1afc1:	vmovdqa64 -0x37c57cb(%rip),%zmm9        # 455800 <link_test_kinds.counts+0x5520>
 3c1afcb:	vmovdqa64 -0x37c5795(%rip),%zmm10        # 455840 <link_test_kinds.counts+0x5560>
 3c1afd5:	vmovdqa64 %zmm3,%zmm0
 3c1afdb:	vmovdqa64 -0x37c56a5(%rip),%zmm11        # 455940 <link_test_kinds.counts+0x5660>
 3c1afe5:	vmovdqa64 %zmm2,%zmm12
 3c1afeb:	add    $0xc0,%rdx
 3c1aff2:	add    $0x8,%r14
 3c1aff6:	vpermt2q %zmm2,%zmm9,%zmm0
 3c1affc:	vpermt2q %zmm4,%zmm10,%zmm0
 3c1b002:	vmovdqa64 -0x37c570c(%rip),%zmm10        # 455900 <link_test_kinds.counts+0x5620>
 3c1b00c:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1b013:	vpermt2q %zmm3,%zmm10,%zmm12
 3c1b019:	vpermt2q %zmm4,%zmm11,%zmm12
 3c1b01f:	vpcmpnleuq %zmm8,%zmm12,%k1
 3c1b026:	kortestb %k1,%k0
 3c1b02a:	je     3c1af0d <foreign_debug_check_vector_range+0x7cd>
 3c1b030:	jmp    3c1b03a <foreign_debug_check_vector_range+0x8fa>
 3c1b032:	mov    %rdi,%rax
 3c1b035:	jmp    3c1af1c <foreign_debug_check_vector_range+0x7dc>
 3c1b03a:	test   %sil,%sil
 3c1b03d:	mov    $0xffffffffffffffff,%rsi
 3c1b044:	movq   $0x0,0x28(%rsp)
 3c1b04d:	cmove  %rsi,%rcx
 3c1b051:	mov    $0x1,%sil
 3c1b054:	mov    %esi,0xc(%rsp)
 3c1b058:	mov    $0x1,%sil
 3c1b05b:	mov    %rsi,0x10(%rsp)
 3c1b060:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1b065:	test   %sil,%sil
 3c1b068:	mov    $0xffffffffffffffff,%rdx
 3c1b06f:	mov    $0x1,%sil
 3c1b072:	movq   $0x0,0x28(%rsp)
 3c1b07b:	cmove  %rdx,%rcx
 3c1b07f:	mov    $0x1,%dl
 3c1b081:	mov    %esi,0xc(%rsp)
 3c1b085:	mov    $0x1,%sil
 3c1b088:	mov    %rsi,0x10(%rsp)
 3c1b08d:	jmp    3c1aa4e <foreign_debug_check_vector_range+0x30e>
 3c1b092:	movl   $0x0,0xc(%rsp)
 3c1b09a:	mov    %r9,%r13
 3c1b09d:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1b0a2:	kmovd  %k0,%edi
 3c1b0a6:	test   %dil,%dil
 3c1b0a9:	jne    3c1b0da <foreign_debug_check_vector_range+0x99a>
 3c1b0ab:	mov    0x24(%rsp),%esi
 3c1b0af:	xor    $0x1,%sil
 3c1b0b3:	test   $0x1,%sil
 3c1b0b7:	je     3c1b0da <foreign_debug_check_vector_range+0x99a>
 3c1b0b9:	mov    0x58(%rsp),%rsi
 3c1b0be:	xor    $0x1,%sil
 3c1b0c2:	or     0x30(%rsp),%sil
 3c1b0c7:	test   $0x1,%sil
 3c1b0cb:	je     3c1b0da <foreign_debug_check_vector_range+0x99a>
 3c1b0cd:	testb  $0x1,0x30(%rsp)
 3c1b0d2:	jne    3c1b0e5 <foreign_debug_check_vector_range+0x9a5>
 3c1b0d4:	vpxor  %xmm5,%xmm5,%xmm5
 3c1b0d8:	jmp    3c1b0f0 <foreign_debug_check_vector_range+0x9b0>
 3c1b0da:	test   %dil,%dil
 3c1b0dd:	jne    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1b0e3:	jmp    3c1b14b <foreign_debug_check_vector_range+0xa0b>
 3c1b0e5:	mov    0x40(%rsp),%rsi
 3c1b0ea:	vpbroadcastq %rsi,%zmm5
 3c1b0f0:	vmovdqa64 -0x37c57fa(%rip),%zmm7        # 455900 <link_test_kinds.counts+0x5620>
 3c1b0fa:	vmovdqa64 -0x37c57c4(%rip),%zmm8        # 455940 <link_test_kinds.counts+0x5660>
 3c1b104:	vmovdqa64 %zmm2,%zmm6
 3c1b10a:	testb  $0x1,0x68(%rsp)
 3c1b10f:	vpermt2q %zmm3,%zmm7,%zmm6
 3c1b115:	vpermt2q %zmm4,%zmm8,%zmm6
 3c1b11b:	vpaddq %zmm6,%zmm5,%zmm5
 3c1b121:	je     3c1b12d <foreign_debug_check_vector_range+0x9ed>
 3c1b123:	vpaddq -0x37bb725(%rip){1to8},%zmm5,%zmm5        # 45fa08 <foreign_debug_test_merge.lane_counts+0x688>
 3c1b12d:	vpcmpnleuq -0x37bb728(%rip){1to8},%zmm5,%k0        # 45fa10 <foreign_debug_test_merge.lane_counts+0x690>
 3c1b138:	kortestb %k0,%k0
 3c1b13c:	je     3c1b14b <foreign_debug_check_vector_range+0xa0b>
 3c1b13e:	movl   $0x0,0x24(%rsp)
 3c1b146:	jmp    3c1a9df <foreign_debug_check_vector_range+0x29f>
 3c1b14b:	vmovdqa64 -0x37c57d5(%rip),%zmm2        # 455980 <link_test_kinds.counts+0x56a0>
 3c1b155:	mov    0x18(%rsp),%rsi
 3c1b15a:	mov    0x78(%rsp),%rdi
 3c1b15f:	vpbroadcastq %rsi,%zmm1
 3c1b165:	vpaddq %zmm0,%zmm1,%zmm1
 3c1b16b:	vpermq %zmm0,%zmm2,%zmm0
 3c1b171:	vpcmpnleuq %zmm0,%zmm1,%k0
 3c1b178:	kmovd  %k0,%edx
 3c1b17c:	and    $0x7f,%dl
 3c1b17f:	cmp    $0xffffffffffffffff,%rax
 3c1b183:	cmove  %rdi,%rax
 3c1b187:	add    %rsi,%r11
 3c1b18a:	cmp    %rcx,%rdi
 3c1b18d:	mov    $0xffffffffffffffff,%rsi
 3c1b194:	cmovb  %rsi,%r11
 3c1b198:	neg    %dl
 3c1b19a:	mov    $0x1,%sil
 3c1b19d:	sbb    %rdx,%rdx
 3c1b1a0:	mov    %esi,0xc(%rsp)
 3c1b1a4:	or     %r11,%rdx
 3c1b1a7:	cmp    $0xffffffffffffffff,%rcx
 3c1b1ab:	cmovne %rdx,%rcx
 3c1b1af:	mov    $0x1,%dl
 3c1b1b1:	jmp    3c1aa4e <foreign_debug_check_vector_range+0x30e>
 3c1b1b6:	mov    %rax,(%r12)
 3c1b1ba:	mov    %rcx,0x8(%r12)
 3c1b1bf:	jmp    3c1b222 <foreign_debug_check_vector_range+0xae2>
 3c1b1c1:	lea    0x0(,%r14,8),%rcx
 3c1b1c9:	lea    (%rcx,%rcx,2),%rdx
 3c1b1cd:	mov    0x8(%rdi,%rdx,1),%rcx
 3c1b1d2:	cmp    $0x15,%ecx
 3c1b1d5:	ja     3c1b1f8 <foreign_debug_check_vector_range+0xab8>
 3c1b1d7:	mov    %ecx,%r8d
 3c1b1da:	and    $0x1f,%r8d
 3c1b1de:	lea    -0x37bdb55(%rip),%rdi        # 45d690 <foreign_driver_report.stages.rel+0x54>
 3c1b1e5:	lea    -0x37bdb44(%rip),%r9        # 45d6a8 <foreign_driver_report.stages.rel+0x6c>
 3c1b1ec:	movzbl (%r8,%rdi,1),%edi
 3c1b1f1:	movzbl (%r8,%r9,1),%r8d
 3c1b1f6:	jmp    3c1b203 <foreign_debug_check_vector_range+0xac3>
 3c1b1f8:	mov    $0x6,%r8d
 3c1b1fe:	mov    $0x3,%edi
 3c1b203:	mov    0x8(%r15),%r9d
 3c1b207:	add    %rdx,%rsi
 3c1b20a:	mov    %r8d,(%rbx)
 3c1b20d:	mov    %r9d,0x4(%rbx)
 3c1b211:	mov    %edi,0x10(%rbx)
 3c1b214:	mov    %eax,0x14(%rbx)
 3c1b217:	mov    %r14d,0x1c(%rbx)
 3c1b21b:	mov    %ecx,0x20(%rbx)
 3c1b21e:	mov    %rsi,0x28(%rbx)
 3c1b222:	add    $0xb8,%rsp
 3c1b229:	pop    %rbx
 3c1b22a:	pop    %r12
 3c1b22c:	pop    %r13
 3c1b22e:	pop    %r14
 3c1b230:	pop    %r15
 3c1b232:	pop    %rbp
 3c1b233:	vzeroupper
 3c1b236:	ret
 3c1b237:	int3
 3c1b238:	int3
 3c1b239:	int3
 3c1b23a:	int3
 3c1b23b:	int3
 3c1b23c:	int3
 3c1b23d:	int3
 3c1b23e:	int3
 3c1b23f:	int3
