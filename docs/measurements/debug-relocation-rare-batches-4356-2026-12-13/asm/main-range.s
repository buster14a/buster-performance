0000000003c1dac0 <foreign_debug_check_vector_range>:
 3c1dac0:	push   %rbp
 3c1dac1:	push   %r15
 3c1dac3:	push   %r14
 3c1dac5:	push   %r13
 3c1dac7:	push   %r12
 3c1dac9:	push   %rbx
 3c1daca:	sub    $0xb8,%rsp
 3c1dad1:	vpxor  %xmm0,%xmm0,%xmm0
 3c1dad5:	vmovdqu %ymm0,0x10(%rdi)
 3c1dada:	vmovdqu %ymm0,(%rdi)
 3c1dade:	mov    %rdx,%r14
 3c1dae1:	mov    %r8,%r12
 3c1dae4:	mov    %rdi,%rbx
 3c1dae7:	mov    %rsi,%r15
 3c1daea:	mov    (%rsi),%rdx
 3c1daed:	mov    0xc(%rsi),%eax
 3c1daf0:	mov    0x38(%rdx),%rdi
 3c1daf4:	mov    0x48(%rdx),%r8
 3c1daf8:	mov    %rax,%r9
 3c1dafb:	mov    %rdx,0x60(%rsp)
 3c1db00:	shl    $0x6,%r9
 3c1db04:	movabs $0xaaaaaaaaaaaaaaab,%rdx
 3c1db0e:	add    %rdi,%r8
 3c1db11:	mov    0x18(%r9,%r8,1),%rsi
 3c1db16:	mov    0x4(%r9,%r8,1),%r10d
 3c1db1b:	mulx   0x20(%r9,%r8,1),%rbp,%rbp
 3c1db22:	add    %rsi,%rdi
 3c1db25:	mov    %rdi,%rdx
 3c1db28:	shr    $0x4,%rbp
 3c1db2c:	cmp    %rbp,%rcx
 3c1db2f:	cmovb  %rcx,%rbp
 3c1db33:	xor    %ecx,%ecx
 3c1db35:	cmp    $0x8,%r10d
 3c1db39:	cmove  %rcx,%rdx
 3c1db3d:	cmove  %rcx,%rbp
 3c1db41:	mov    %rdx,0x80(%rsp)
 3c1db49:	cmp    %rbp,%r14
 3c1db4c:	jae    3c1e5a2 <foreign_debug_check_vector_range+0xae2>
 3c1db52:	mov    0x60(%rsp),%rcx
 3c1db57:	cmpl   $0x0,0x80(%rcx)
 3c1db5e:	je     3c1e541 <foreign_debug_check_vector_range+0xa81>
 3c1db64:	mov    (%r12),%rax
 3c1db68:	mov    0x8(%r12),%rcx
 3c1db6d:	mov    $0xff,%r10d
 3c1db73:	mov    $0xffffffffffffffff,%r13
 3c1db7a:	movq   $0x0,0x18(%rsp)
 3c1db83:	movq   $0x0,0x48(%rsp)
 3c1db8c:	movq   $0x0,0x50(%rsp)
 3c1db95:	movq   $0x0,0x40(%rsp)
 3c1db9e:	movl   $0x0,0xc(%rsp)
 3c1dba6:	movq   $0x0,0x58(%rsp)
 3c1dbaf:	movl   $0x0,0x24(%rsp)
 3c1dbb7:	movq   $0x0,0x68(%rsp)
 3c1dbc0:	movq   $0x0,0x30(%rsp)
 3c1dbc9:	movq   $0x0,0x10(%rsp)
 3c1dbd2:	movq   $0x0,0x28(%rsp)
 3c1dbdb:	mov    %r15,0x38(%rsp)
 3c1dbe0:	mov    0x80(%rsp),%rsi
 3c1dbe8:	lea    (%r14,%r14,2),%rdx
 3c1dbec:	mov    %rbp,%rdi
 3c1dbef:	sub    %r14,%rdi
 3c1dbf2:	mov    $0x8,%r8d
 3c1dbf8:	lea    (%rsi,%rdx,8),%rdx
 3c1dbfc:	cmp    $0x8,%rdi
 3c1dc00:	cmovb  %rdi,%r8
 3c1dc04:	jb     3c1dcc0 <foreign_debug_check_vector_range+0x200>
 3c1dc0a:	vmovdqu64 (%rdx),%zmm3
 3c1dc10:	vmovdqu64 0x40(%rdx),%zmm2
 3c1dc17:	vmovdqa64 -0x37c81a1(%rip),%zmm1        # 455a80 <link_test_kinds.counts+0x57a0>
 3c1dc21:	vmovdqu64 0x80(%rdx),%zmm4
 3c1dc28:	vmovdqa64 -0x37c8132(%rip),%zmm5        # 455b00 <link_test_kinds.counts+0x5820>
 3c1dc32:	vmovdqa64 -0x37c80fc(%rip),%zmm6        # 455b40 <link_test_kinds.counts+0x5860>
 3c1dc3c:	vmovdqa64 %zmm3,%zmm0
 3c1dc42:	vpermt2q %zmm2,%zmm1,%zmm0
 3c1dc48:	vmovdqa64 -0x37c8192(%rip),%zmm1        # 455ac0 <link_test_kinds.counts+0x57e0>
 3c1dc52:	vpermt2q %zmm4,%zmm1,%zmm0
 3c1dc58:	vmovdqa64 %zmm3,%zmm1
 3c1dc5e:	vpermt2q %zmm2,%zmm5,%zmm1
 3c1dc64:	vpbroadcastq 0x8(%rdx),%zmm5
 3c1dc6b:	vpermt2q %zmm4,%zmm6,%zmm1
 3c1dc71:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1dc78:	kortestw %k0,%k0
 3c1dc7c:	jne    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1dc82:	mov    (%rdx),%rsi
 3c1dc85:	mov    0x8(%rdx),%r9
 3c1dc89:	mov    0xa8(%rdx),%r11
 3c1dc90:	cmp    %r13,%r9
 3c1dc93:	jne    3c1dde8 <foreign_debug_check_vector_range+0x328>
 3c1dc99:	testb  $0x1,0xc(%rsp)
 3c1dc9e:	je     3c1df70 <foreign_debug_check_vector_range+0x4b0>
 3c1dca4:	mov    %rsi,0x78(%rsp)
 3c1dca9:	mov    0x10(%r15),%rdi
 3c1dcad:	testb  $0x1,0x10(%rsp)
 3c1dcb2:	jne    3c1dffb <foreign_debug_check_vector_range+0x53b>
 3c1dcb8:	jmp    3c1e1c6 <foreign_debug_check_vector_range+0x706>
 3c1dcbd:	nopl   (%rax)
 3c1dcc0:	lea    (%r8,%r8,2),%esi
 3c1dcc4:	vpxor  %xmm4,%xmm4,%xmm4
 3c1dcc8:	cmp    $0x3,%rdi
 3c1dccc:	jb     3c1dd00 <foreign_debug_check_vector_range+0x240>
 3c1dcce:	lea    -0x8(%rsi),%r9d
 3c1dcd2:	bzhi   %r9d,%r10d,%r9d
 3c1dcd7:	kmovd  %r9d,%k1
 3c1dcdc:	vmovdqu64 0x40(%rdx),%zmm2{%k1}{z}
 3c1dce3:	cmp    $0x6,%rdi
 3c1dce7:	jb     3c1dd04 <foreign_debug_check_vector_range+0x244>
 3c1dce9:	lea    -0x10(%rsi),%edi
 3c1dcec:	bzhi   %edi,%r10d,%edi
 3c1dcf1:	kmovd  %edi,%k1
 3c1dcf5:	vmovdqu64 0x80(%rdx),%zmm4{%k1}{z}
 3c1dcfc:	jmp    3c1dd04 <foreign_debug_check_vector_range+0x244>
 3c1dcfe:	xchg   %ax,%ax
 3c1dd00:	vpxor  %xmm2,%xmm2,%xmm2
 3c1dd04:	bzhi   %esi,%r10d,%esi
 3c1dd09:	vmovdqa64 -0x37c8293(%rip),%zmm1        # 455a80 <link_test_kinds.counts+0x57a0>
 3c1dd13:	vmovdqa64 -0x37c821d(%rip),%zmm5        # 455b00 <link_test_kinds.counts+0x5820>
 3c1dd1d:	vmovdqa64 -0x37c81e7(%rip),%zmm6        # 455b40 <link_test_kinds.counts+0x5860>
 3c1dd27:	kmovd  %esi,%k1
 3c1dd2b:	vmovdqu64 (%rdx),%zmm3{%k1}{z}
 3c1dd31:	vmovdqa64 %zmm3,%zmm0
 3c1dd37:	vpermt2q %zmm2,%zmm1,%zmm0
 3c1dd3d:	vmovdqa64 -0x37c8287(%rip),%zmm1        # 455ac0 <link_test_kinds.counts+0x57e0>
 3c1dd47:	vpermt2q %zmm4,%zmm1,%zmm0
 3c1dd4d:	vmovdqa64 %zmm3,%zmm1
 3c1dd53:	vpermt2q %zmm2,%zmm5,%zmm1
 3c1dd59:	vpermt2q %zmm4,%zmm6,%zmm1
 3c1dd5f:	vmovdqa64 -0x37c81e9(%rip),%zmm5        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1dd69:	lea    0x88(%rsp),%rdi
 3c1dd71:	mov    %rax,(%r12)
 3c1dd75:	mov    %rcx,0x8(%r12)
 3c1dd7a:	mov    %r15,%rsi
 3c1dd7d:	mov    %r14,%rcx
 3c1dd80:	mov    %r12,%r9
 3c1dd83:	vpermt2q %zmm3,%zmm5,%zmm2
 3c1dd89:	vmovdqa64 -0x37c81d3(%rip),%zmm5        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1dd93:	vpermt2q %zmm4,%zmm5,%zmm2
 3c1dd99:	call   3c1e5c0 <foreign_debug_check_mixed_batch>
 3c1dd9e:	vmovdqu 0x98(%rsp),%ymm1
 3c1dda7:	vmovdqu 0x88(%rsp),%ymm0
 3c1ddb0:	mov    $0xff,%r10d
 3c1ddb6:	vmovdqu %ymm1,0x10(%rbx)
 3c1ddbb:	vmovdqu %ymm0,(%rbx)
 3c1ddbf:	cmpl   $0x0,(%rbx)
 3c1ddc2:	mov    (%r12),%rax
 3c1ddc6:	mov    0x8(%r12),%rcx
 3c1ddcb:	sete   %dl
 3c1ddce:	test   %dl,%dl
 3c1ddd0:	je     3c1e536 <foreign_debug_check_vector_range+0xa76>
 3c1ddd6:	add    $0x8,%r14
 3c1ddda:	cmp    %rbp,%r14
 3c1dddd:	jb     3c1dbe0 <foreign_debug_check_vector_range+0x120>
 3c1dde3:	jmp    3c1e536 <foreign_debug_check_vector_range+0xa76>
 3c1dde8:	mov    %r11,0x70(%rsp)
 3c1dded:	mov    %r9,%r11
 3c1ddf0:	shr    $0x20,%r11
 3c1ddf4:	cmp    $0x15,%r9d
 3c1ddf8:	mov    %rsi,0x78(%rsp)
 3c1ddfd:	mov    %r9d,%r10d
 3c1de00:	sete   %sil
 3c1de04:	and    $0xffffffef,%r10d
 3c1de08:	xor    %edi,%edi
 3c1de0a:	cmp    $0x1,%r10d
 3c1de0e:	mov    %rsi,0x68(%rsp)
 3c1de13:	sete   %r13b
 3c1de17:	test   %r11,%r11
 3c1de1a:	setne  %r10b
 3c1de1e:	mov    %r10,0x58(%rsp)
 3c1de23:	je     3c1de3d <foreign_debug_check_vector_range+0x37d>
 3c1de25:	mov    0x60(%rsp),%r10
 3c1de2a:	cmp    0x80(%r10),%r11d
 3c1de31:	jae    3c1de3d <foreign_debug_check_vector_range+0x37d>
 3c1de33:	mov    0x20(%r15),%rsi
 3c1de37:	mov    (%rsi,%r11,8),%r10
 3c1de3b:	jmp    3c1de40 <foreign_debug_check_vector_range+0x380>
 3c1de3d:	xor    %r10d,%r10d
 3c1de40:	mov    %r13b,%dil
 3c1de43:	test   %r11,%r11
 3c1de46:	mov    %r13d,0x24(%rsp)
 3c1de4b:	movl   $0x0,0xc(%rsp)
 3c1de53:	lea    0x4(,%rdi,4),%rsi
 3c1de5b:	mov    %r10,%rdi
 3c1de5e:	mov    %rsi,0x18(%rsp)
 3c1de63:	setne  %sil
 3c1de67:	shr    $0x3d,%rdi
 3c1de6b:	cmp    $0x1,%rdi
 3c1de6f:	sete   %r13b
 3c1de73:	and    %sil,%r13b
 3c1de76:	cmp    $0x3,%rdi
 3c1de7a:	mov    %r13,0x30(%rsp)
 3c1de7f:	sete   %r13b
 3c1de83:	and    %sil,%r13b
 3c1de86:	mov    %r13,0x10(%rsp)
 3c1de8b:	cmp    $0x15,%r9d
 3c1de8f:	ja     3c1df92 <foreign_debug_check_vector_range+0x4d2>
 3c1de95:	mov    $0x220402,%esi
 3c1de9a:	bt     %r9d,%esi
 3c1de9e:	jae    3c1df92 <foreign_debug_check_vector_range+0x4d2>
 3c1dea4:	mov    0x60(%rsp),%r13
 3c1dea9:	test   %r11,%r11
 3c1deac:	setne  %sil
 3c1deb0:	cmp    $0x4,%rdi
 3c1deb4:	sete   %dil
 3c1deb8:	mov    0x80(%r13),%r13d
 3c1debf:	cmp    %r13,%r11
 3c1dec2:	jae    3c1df7d <foreign_debug_check_vector_range+0x4bd>
 3c1dec8:	and    %dil,%sil
 3c1decb:	jne    3c1df7d <foreign_debug_check_vector_range+0x4bd>
 3c1ded1:	mov    %r9d,%esi
 3c1ded4:	or     $0x4,%esi
 3c1ded7:	cmp    $0x15,%esi
 3c1deda:	jne    3c1df9a <foreign_debug_check_vector_range+0x4da>
 3c1dee0:	mov    0x30(%rsp),%rsi
 3c1dee5:	mov    0x10(%rsp),%r11
 3c1deea:	mov    0x38(%rsp),%r15
 3c1deef:	mov    %esi,%edi
 3c1def1:	or     %r11b,%dil
 3c1def4:	xor    $0x1,%dil
 3c1def8:	mov    %edi,%esi
 3c1defa:	and    %r11b,%sil
 3c1defd:	test   $0x1,%sil
 3c1df01:	je     3c1dfb6 <foreign_debug_check_vector_range+0x4f6>
 3c1df07:	mov    %r10,%rsi
 3c1df0a:	shr    $0x3c,%rsi
 3c1df0e:	mov    %r10d,%edi
 3c1df11:	mov    %rdi,0x50(%rsp)
 3c1df16:	mov    0x30(%r15),%rdi
 3c1df1a:	mov    0x70(%rsp),%r11
 3c1df1f:	mov    %r9,%r13
 3c1df22:	and    $0x1,%esi
 3c1df25:	mov    %rsi,0x28(%rsp)
 3c1df2a:	mov    $0x1c20,%esi
 3c1df2f:	bextr  %rsi,%r10,%rsi
 3c1df34:	mov    $0xff,%r10d
 3c1df3a:	lea    (%rsi,%rsi,4),%rsi
 3c1df3e:	shl    $0x4,%rsi
 3c1df42:	mov    0x10(%rdi,%rsi,1),%rsi
 3c1df47:	mov    %rsi,0x48(%rsp)
 3c1df4c:	mov    $0x1,%sil
 3c1df4f:	mov    %rsi,0x58(%rsp)
 3c1df54:	mov    $0x1,%sil
 3c1df57:	mov    %rsi,0x10(%rsp)
 3c1df5c:	mov    0x10(%r15),%rdi
 3c1df60:	testb  $0x1,0x10(%rsp)
 3c1df65:	jne    3c1dffb <foreign_debug_check_vector_range+0x53b>
 3c1df6b:	jmp    3c1e1c6 <foreign_debug_check_vector_range+0x706>
 3c1df70:	movl   $0x0,0xc(%rsp)
 3c1df78:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1df7d:	mov    0x38(%rsp),%r15
 3c1df82:	movl   $0x0,0xc(%rsp)
 3c1df8a:	mov    %r9,%r13
 3c1df8d:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1df92:	mov    %r9,%r13
 3c1df95:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1df9a:	mov    0x38(%rsp),%r15
 3c1df9f:	mov    0x10(%rsp),%r11
 3c1dfa4:	mov    $0x1,%dil
 3c1dfa7:	mov    %edi,%esi
 3c1dfa9:	and    %r11b,%sil
 3c1dfac:	test   $0x1,%sil
 3c1dfb0:	jne    3c1df07 <foreign_debug_check_vector_range+0x447>
 3c1dfb6:	mov    $0x3d,%sil
 3c1dfb9:	and    $0x1,%dil
 3c1dfbd:	mov    0x40(%rsp),%r11
 3c1dfc2:	bzhi   %rsi,%r10,%rsi
 3c1dfc7:	test   %dil,0x30(%rsp)
 3c1dfcc:	cmovne %rsi,%r11
 3c1dfd0:	mov    %r11,0x40(%rsp)
 3c1dfd5:	mov    0x70(%rsp),%r11
 3c1dfda:	test   %dil,%dil
 3c1dfdd:	je     3c1e412 <foreign_debug_check_vector_range+0x952>
 3c1dfe3:	mov    %r9,%r13
 3c1dfe6:	mov    $0xff,%r10d
 3c1dfec:	mov    0x10(%r15),%rdi
 3c1dff0:	testb  $0x1,0x10(%rsp)
 3c1dff5:	je     3c1e1c6 <foreign_debug_check_vector_range+0x706>
 3c1dffb:	testb  $0x1,0x28(%rsp)
 3c1e000:	jne    3c1e1c6 <foreign_debug_check_vector_range+0x706>
 3c1e006:	mov    %rdi,%rsi
 3c1e009:	sub    0x18(%rsp),%rsi
 3c1e00e:	jb     3c1e1c6 <foreign_debug_check_vector_range+0x706>
 3c1e014:	vmovdqa64 -0x37c849e(%rip),%zmm9        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1e01e:	vpbroadcastq %rsi,%zmm6
 3c1e024:	mov    0x18(%rsp),%rsi
 3c1e029:	vmovdqa64 %zmm2,%zmm10
 3c1e02f:	mov    0x50(%rsp),%rdi
 3c1e034:	cmp    $0xffffffffffffffff,%rcx
 3c1e038:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1e03f:	vpbroadcastq %rsi,%zmm7
 3c1e045:	mov    0x48(%rsp),%rsi
 3c1e04a:	vpermt2q %zmm3,%zmm9,%zmm10
 3c1e050:	vpbroadcastq %rsi,%zmm8
 3c1e056:	setne  %sil
 3c1e05a:	test   %rdi,%rdi
 3c1e05d:	je     3c1e26c <foreign_debug_check_vector_range+0x7ac>
 3c1e063:	vmovdqa64 -0x37c84ad(%rip),%zmm11        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e06d:	vpbroadcastq %rdi,%zmm9
 3c1e073:	vpermt2q %zmm4,%zmm11,%zmm10
 3c1e079:	vpaddq %zmm9,%zmm10,%zmm10
 3c1e07f:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1e086:	kortestb %k1,%k0
 3c1e08a:	jne    3c1e3ba <foreign_debug_check_vector_range+0x8fa>
 3c1e090:	vmovq  %xmm3,%rdi
 3c1e095:	cmp    $0xffffffffffffffff,%rax
 3c1e099:	je     3c1e1be <foreign_debug_check_vector_range+0x6fe>
 3c1e09f:	vpaddq %zmm7,%zmm0,%zmm1
 3c1e0a5:	valignq $0x1,%zmm0,%zmm0,%zmm0
 3c1e0ac:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1e0b3:	kmovd  %k0,%r9d
 3c1e0b7:	and    $0x7f,%r9b
 3c1e0bb:	cmp    $0x7f,%r9b
 3c1e0bf:	sete   %r9b
 3c1e0c3:	cmp    %rcx,%rdi
 3c1e0c6:	lea    0x10(%r14),%rdi
 3c1e0ca:	setae  %cl
 3c1e0cd:	and    %cl,%sil
 3c1e0d0:	mov    0xa8(%rdx),%rcx
 3c1e0d7:	add    0x18(%rsp),%rcx
 3c1e0dc:	and    %r9b,%sil
 3c1e0df:	cmp    %rbp,%rdi
 3c1e0e2:	ja     3c1e3e5 <foreign_debug_check_vector_range+0x925>
 3c1e0e8:	lea    0x30(%r14),%rdi
 3c1e0ec:	cmp    %rbp,%rdi
 3c1e0ef:	ja     3c1e0f8 <foreign_debug_check_vector_range+0x638>
 3c1e0f1:	prefetcht0 0x3c0(%rdx)
 3c1e0f8:	vmovdqu64 0xc0(%rdx),%zmm3
 3c1e0ff:	vmovdqu64 0x100(%rdx),%zmm2
 3c1e106:	vmovdqa64 -0x37c8610(%rip),%zmm0        # 455b00 <link_test_kinds.counts+0x5820>
 3c1e110:	vmovdqu64 0x140(%rdx),%zmm4
 3c1e117:	vmovdqa64 -0x37c85e1(%rip),%zmm10        # 455b40 <link_test_kinds.counts+0x5860>
 3c1e121:	vmovdqa64 %zmm3,%zmm1
 3c1e127:	vpermt2q %zmm2,%zmm0,%zmm1
 3c1e12d:	vpermt2q %zmm4,%zmm10,%zmm1
 3c1e133:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1e13a:	kortestw %k0,%k0
 3c1e13e:	jne    3c1e3e5 <foreign_debug_check_vector_range+0x925>
 3c1e144:	vmovdqa64 -0x37c86ce(%rip),%zmm10        # 455a80 <link_test_kinds.counts+0x57a0>
 3c1e14e:	vmovdqa64 -0x37c8698(%rip),%zmm11        # 455ac0 <link_test_kinds.counts+0x57e0>
 3c1e158:	vmovdqa64 %zmm3,%zmm0
 3c1e15e:	vmovdqa64 -0x37c85a8(%rip),%zmm12        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e168:	vmovdqa64 %zmm2,%zmm13
 3c1e16e:	add    $0xc0,%rdx
 3c1e175:	add    $0x8,%r14
 3c1e179:	vpermt2q %zmm2,%zmm10,%zmm0
 3c1e17f:	vpermt2q %zmm4,%zmm11,%zmm0
 3c1e185:	vmovdqa64 -0x37c860f(%rip),%zmm11        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1e18f:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1e196:	vpermt2q %zmm3,%zmm11,%zmm13
 3c1e19c:	vpermt2q %zmm4,%zmm12,%zmm13
 3c1e1a2:	vpaddq %zmm9,%zmm13,%zmm10
 3c1e1a8:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1e1af:	kortestb %k1,%k0
 3c1e1b3:	je     3c1e090 <foreign_debug_check_vector_range+0x5d0>
 3c1e1b9:	jmp    3c1e3ba <foreign_debug_check_vector_range+0x8fa>
 3c1e1be:	mov    %rdi,%rax
 3c1e1c1:	jmp    3c1e09f <foreign_debug_check_vector_range+0x5df>
 3c1e1c6:	sub    0x18(%rsp),%rdi
 3c1e1cb:	mov    $0x1,%sil
 3c1e1ce:	mov    %esi,0xc(%rsp)
 3c1e1d2:	jb     3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1e1d8:	vpbroadcastq %rdi,%zmm5
 3c1e1de:	mov    0x10(%rsp),%rdi
 3c1e1e3:	not    %dil
 3c1e1e6:	vpcmpnleuq %zmm5,%zmm0,%k0
 3c1e1ed:	kortestb %k0,%k0
 3c1e1f1:	setne  %sil
 3c1e1f5:	or     %sil,%dil
 3c1e1f8:	test   $0x1,%dil
 3c1e1fc:	jne    3c1e422 <foreign_debug_check_vector_range+0x962>
 3c1e202:	testb  $0x1,0x28(%rsp)
 3c1e207:	vpxor  %xmm5,%xmm5,%xmm5
 3c1e20b:	jne    3c1e233 <foreign_debug_check_vector_range+0x773>
 3c1e20d:	vmovdqa64 -0x37c8697(%rip),%zmm6        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1e217:	vmovdqa64 -0x37c8661(%rip),%zmm7        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e221:	vmovdqa64 %zmm2,%zmm5
 3c1e227:	vpermt2q %zmm3,%zmm6,%zmm5
 3c1e22d:	vpermt2q %zmm4,%zmm7,%zmm5
 3c1e233:	mov    0x50(%rsp),%rsi
 3c1e238:	vpbroadcastq %rsi,%zmm6
 3c1e23e:	mov    0x48(%rsp),%rsi
 3c1e243:	vpaddq %zmm5,%zmm6,%zmm5
 3c1e249:	vpbroadcastq %rsi,%zmm6
 3c1e24f:	mov    $0x1,%sil
 3c1e252:	vpcmpnleuq %zmm6,%zmm5,%k0
 3c1e259:	mov    %esi,0xc(%rsp)
 3c1e25d:	kortestb %k0,%k0
 3c1e261:	jne    3c1e3d8 <foreign_debug_check_vector_range+0x918>
 3c1e267:	jmp    3c1e4cb <foreign_debug_check_vector_range+0xa0b>
 3c1e26c:	vmovdqa64 -0x37c86b6(%rip),%zmm9        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e276:	vpermt2q %zmm4,%zmm9,%zmm10
 3c1e27c:	vpcmpnleuq %zmm8,%zmm10,%k1
 3c1e283:	kortestb %k1,%k0
 3c1e287:	jne    3c1e3ba <foreign_debug_check_vector_range+0x8fa>
 3c1e28d:	vmovq  %xmm3,%rdi
 3c1e292:	cmp    $0xffffffffffffffff,%rax
 3c1e296:	je     3c1e3b2 <foreign_debug_check_vector_range+0x8f2>
 3c1e29c:	vpaddq %zmm7,%zmm0,%zmm1
 3c1e2a2:	valignq $0x1,%zmm0,%zmm0,%zmm0
 3c1e2a9:	vpcmpleuq %zmm0,%zmm1,%k0
 3c1e2b0:	kmovd  %k0,%r9d
 3c1e2b4:	and    $0x7f,%r9b
 3c1e2b8:	cmp    $0x7f,%r9b
 3c1e2bc:	sete   %r9b
 3c1e2c0:	cmp    %rcx,%rdi
 3c1e2c3:	lea    0x10(%r14),%rdi
 3c1e2c7:	setae  %cl
 3c1e2ca:	and    %cl,%sil
 3c1e2cd:	mov    0xa8(%rdx),%rcx
 3c1e2d4:	add    0x18(%rsp),%rcx
 3c1e2d9:	and    %r9b,%sil
 3c1e2dc:	cmp    %rbp,%rdi
 3c1e2df:	ja     3c1e3e5 <foreign_debug_check_vector_range+0x925>
 3c1e2e5:	lea    0x30(%r14),%rdi
 3c1e2e9:	cmp    %rbp,%rdi
 3c1e2ec:	ja     3c1e2f5 <foreign_debug_check_vector_range+0x835>
 3c1e2ee:	prefetcht0 0x3c0(%rdx)
 3c1e2f5:	vmovdqu64 0xc0(%rdx),%zmm3
 3c1e2fc:	vmovdqu64 0x100(%rdx),%zmm2
 3c1e303:	vmovdqa64 -0x37c880d(%rip),%zmm0        # 455b00 <link_test_kinds.counts+0x5820>
 3c1e30d:	vmovdqu64 0x140(%rdx),%zmm4
 3c1e314:	vmovdqa64 -0x37c87de(%rip),%zmm9        # 455b40 <link_test_kinds.counts+0x5860>
 3c1e31e:	vmovdqa64 %zmm3,%zmm1
 3c1e324:	vpermt2q %zmm2,%zmm0,%zmm1
 3c1e32a:	vpermt2q %zmm4,%zmm9,%zmm1
 3c1e330:	vpcmpneqd %zmm5,%zmm1,%k0
 3c1e337:	kortestw %k0,%k0
 3c1e33b:	jne    3c1e3e5 <foreign_debug_check_vector_range+0x925>
 3c1e341:	vmovdqa64 -0x37c88cb(%rip),%zmm9        # 455a80 <link_test_kinds.counts+0x57a0>
 3c1e34b:	vmovdqa64 -0x37c8895(%rip),%zmm10        # 455ac0 <link_test_kinds.counts+0x57e0>
 3c1e355:	vmovdqa64 %zmm3,%zmm0
 3c1e35b:	vmovdqa64 -0x37c87a5(%rip),%zmm11        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e365:	vmovdqa64 %zmm2,%zmm12
 3c1e36b:	add    $0xc0,%rdx
 3c1e372:	add    $0x8,%r14
 3c1e376:	vpermt2q %zmm2,%zmm9,%zmm0
 3c1e37c:	vpermt2q %zmm4,%zmm10,%zmm0
 3c1e382:	vmovdqa64 -0x37c880c(%rip),%zmm10        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1e38c:	vpcmpnleuq %zmm6,%zmm0,%k0
 3c1e393:	vpermt2q %zmm3,%zmm10,%zmm12
 3c1e399:	vpermt2q %zmm4,%zmm11,%zmm12
 3c1e39f:	vpcmpnleuq %zmm8,%zmm12,%k1
 3c1e3a6:	kortestb %k1,%k0
 3c1e3aa:	je     3c1e28d <foreign_debug_check_vector_range+0x7cd>
 3c1e3b0:	jmp    3c1e3ba <foreign_debug_check_vector_range+0x8fa>
 3c1e3b2:	mov    %rdi,%rax
 3c1e3b5:	jmp    3c1e29c <foreign_debug_check_vector_range+0x7dc>
 3c1e3ba:	test   %sil,%sil
 3c1e3bd:	mov    $0xffffffffffffffff,%rsi
 3c1e3c4:	movq   $0x0,0x28(%rsp)
 3c1e3cd:	cmove  %rsi,%rcx
 3c1e3d1:	mov    $0x1,%sil
 3c1e3d4:	mov    %esi,0xc(%rsp)
 3c1e3d8:	mov    $0x1,%sil
 3c1e3db:	mov    %rsi,0x10(%rsp)
 3c1e3e0:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1e3e5:	test   %sil,%sil
 3c1e3e8:	mov    $0xffffffffffffffff,%rdx
 3c1e3ef:	mov    $0x1,%sil
 3c1e3f2:	movq   $0x0,0x28(%rsp)
 3c1e3fb:	cmove  %rdx,%rcx
 3c1e3ff:	mov    $0x1,%dl
 3c1e401:	mov    %esi,0xc(%rsp)
 3c1e405:	mov    $0x1,%sil
 3c1e408:	mov    %rsi,0x10(%rsp)
 3c1e40d:	jmp    3c1ddce <foreign_debug_check_vector_range+0x30e>
 3c1e412:	movl   $0x0,0xc(%rsp)
 3c1e41a:	mov    %r9,%r13
 3c1e41d:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1e422:	kmovd  %k0,%edi
 3c1e426:	test   %dil,%dil
 3c1e429:	jne    3c1e45a <foreign_debug_check_vector_range+0x99a>
 3c1e42b:	mov    0x24(%rsp),%esi
 3c1e42f:	xor    $0x1,%sil
 3c1e433:	test   $0x1,%sil
 3c1e437:	je     3c1e45a <foreign_debug_check_vector_range+0x99a>
 3c1e439:	mov    0x58(%rsp),%rsi
 3c1e43e:	xor    $0x1,%sil
 3c1e442:	or     0x30(%rsp),%sil
 3c1e447:	test   $0x1,%sil
 3c1e44b:	je     3c1e45a <foreign_debug_check_vector_range+0x99a>
 3c1e44d:	testb  $0x1,0x30(%rsp)
 3c1e452:	jne    3c1e465 <foreign_debug_check_vector_range+0x9a5>
 3c1e454:	vpxor  %xmm5,%xmm5,%xmm5
 3c1e458:	jmp    3c1e470 <foreign_debug_check_vector_range+0x9b0>
 3c1e45a:	test   %dil,%dil
 3c1e45d:	jne    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1e463:	jmp    3c1e4cb <foreign_debug_check_vector_range+0xa0b>
 3c1e465:	mov    0x40(%rsp),%rsi
 3c1e46a:	vpbroadcastq %rsi,%zmm5
 3c1e470:	vmovdqa64 -0x37c88fa(%rip),%zmm7        # 455b80 <link_test_kinds.counts+0x58a0>
 3c1e47a:	vmovdqa64 -0x37c88c4(%rip),%zmm8        # 455bc0 <link_test_kinds.counts+0x58e0>
 3c1e484:	vmovdqa64 %zmm2,%zmm6
 3c1e48a:	testb  $0x1,0x68(%rsp)
 3c1e48f:	vpermt2q %zmm3,%zmm7,%zmm6
 3c1e495:	vpermt2q %zmm4,%zmm8,%zmm6
 3c1e49b:	vpaddq %zmm6,%zmm5,%zmm5
 3c1e4a1:	je     3c1e4ad <foreign_debug_check_vector_range+0x9ed>
 3c1e4a3:	vpaddq -0x37bead5(%rip){1to8},%zmm5,%zmm5        # 45f9d8 <foreign_debug_test_merge.lane_counts+0x718>
 3c1e4ad:	vpcmpnleuq -0x37bead8(%rip){1to8},%zmm5,%k0        # 45f9e0 <foreign_debug_test_merge.lane_counts+0x720>
 3c1e4b8:	kortestb %k0,%k0
 3c1e4bc:	je     3c1e4cb <foreign_debug_check_vector_range+0xa0b>
 3c1e4be:	movl   $0x0,0x24(%rsp)
 3c1e4c6:	jmp    3c1dd5f <foreign_debug_check_vector_range+0x29f>
 3c1e4cb:	vmovdqa64 -0x37c88d5(%rip),%zmm2        # 455c00 <link_test_kinds.counts+0x5920>
 3c1e4d5:	mov    0x18(%rsp),%rsi
 3c1e4da:	mov    0x78(%rsp),%rdi
 3c1e4df:	vpbroadcastq %rsi,%zmm1
 3c1e4e5:	vpaddq %zmm0,%zmm1,%zmm1
 3c1e4eb:	vpermq %zmm0,%zmm2,%zmm0
 3c1e4f1:	vpcmpnleuq %zmm0,%zmm1,%k0
 3c1e4f8:	kmovd  %k0,%edx
 3c1e4fc:	and    $0x7f,%dl
 3c1e4ff:	cmp    $0xffffffffffffffff,%rax
 3c1e503:	cmove  %rdi,%rax
 3c1e507:	add    %rsi,%r11
 3c1e50a:	cmp    %rcx,%rdi
 3c1e50d:	mov    $0xffffffffffffffff,%rsi
 3c1e514:	cmovb  %rsi,%r11
 3c1e518:	neg    %dl
 3c1e51a:	mov    $0x1,%sil
 3c1e51d:	sbb    %rdx,%rdx
 3c1e520:	mov    %esi,0xc(%rsp)
 3c1e524:	or     %r11,%rdx
 3c1e527:	cmp    $0xffffffffffffffff,%rcx
 3c1e52b:	cmovne %rdx,%rcx
 3c1e52f:	mov    $0x1,%dl
 3c1e531:	jmp    3c1ddce <foreign_debug_check_vector_range+0x30e>
 3c1e536:	mov    %rax,(%r12)
 3c1e53a:	mov    %rcx,0x8(%r12)
 3c1e53f:	jmp    3c1e5a2 <foreign_debug_check_vector_range+0xae2>
 3c1e541:	lea    0x0(,%r14,8),%rcx
 3c1e549:	lea    (%rcx,%rcx,2),%rdx
 3c1e54d:	mov    0x8(%rdi,%rdx,1),%rcx
 3c1e552:	cmp    $0x15,%ecx
 3c1e555:	ja     3c1e578 <foreign_debug_check_vector_range+0xab8>
 3c1e557:	mov    %ecx,%r8d
 3c1e55a:	and    $0x1f,%r8d
 3c1e55e:	lea    -0x37c0f95(%rip),%rdi        # 45d5d0 <foreign_driver_report.stages.rel+0x54>
 3c1e565:	lea    -0x37c0f84(%rip),%r9        # 45d5e8 <foreign_driver_report.stages.rel+0x6c>
 3c1e56c:	movzbl (%r8,%rdi,1),%edi
 3c1e571:	movzbl (%r8,%r9,1),%r8d
 3c1e576:	jmp    3c1e583 <foreign_debug_check_vector_range+0xac3>
 3c1e578:	mov    $0x6,%r8d
 3c1e57e:	mov    $0x3,%edi
 3c1e583:	mov    0x8(%r15),%r9d
 3c1e587:	add    %rdx,%rsi
 3c1e58a:	mov    %r8d,(%rbx)
 3c1e58d:	mov    %r9d,0x4(%rbx)
 3c1e591:	mov    %edi,0x10(%rbx)
 3c1e594:	mov    %eax,0x14(%rbx)
 3c1e597:	mov    %r14d,0x1c(%rbx)
 3c1e59b:	mov    %ecx,0x20(%rbx)
 3c1e59e:	mov    %rsi,0x28(%rbx)
 3c1e5a2:	add    $0xb8,%rsp
 3c1e5a9:	pop    %rbx
 3c1e5aa:	pop    %r12
 3c1e5ac:	pop    %r13
 3c1e5ae:	pop    %r14
 3c1e5b0:	pop    %r15
 3c1e5b2:	pop    %rbp
 3c1e5b3:	vzeroupper
 3c1e5b6:	ret
 3c1e5b7:	int3
 3c1e5b8:	int3
 3c1e5b9:	int3
 3c1e5ba:	int3
 3c1e5bb:	int3
 3c1e5bc:	int3
 3c1e5bd:	int3
 3c1e5be:	int3
 3c1e5bf:	int3
