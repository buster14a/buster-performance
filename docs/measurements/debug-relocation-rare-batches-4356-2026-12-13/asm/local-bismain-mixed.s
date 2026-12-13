0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x48,%rsp
 3c95b9e:	vxorps %xmm3,%xmm3,%xmm3
 3c95ba2:	vmovups %ymm3,0x10(%rdi)
 3c95ba7:	vmovups %ymm3,(%rdi)
 3c95bab:	vpandq -0x384f585(%rip){1to8},%zmm1,%zmm3        # 446630 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95bb5:	vpsrlq $0x20,%zmm1,%zmm4
 3c95bbc:	vpbroadcastq -0x384f5ce(%rip),%zmm1        # 4465f8 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95bc6:	mov    $0xff,%eax
 3c95bcb:	mov    %rdi,%rbx
 3c95bce:	vpcmpeqq -0x384f600(%rip){1to8},%zmm3,%k2        # 4465d8 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bd8:	vpcmpeqq -0x384f5fa(%rip){1to8},%zmm3,%k4        # 4465e8 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95be2:	vpcmpeqq -0x384f60c(%rip){1to8},%zmm3,%k5        # 4465e0 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95bec:	vpcmpeqq -0x384f606(%rip){1to8},%zmm3,%k0        # 4465f0 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95bf6:	bzhi   %r8d,%eax,%eax
 3c95bfb:	kmovd  %eax,%k1
 3c95bff:	vptestmq %zmm4,%zmm4,%k3{%k1}
 3c95c05:	kmovd  %k3,%edi
 3c95c09:	vpxor  %xmm3,%xmm3,%xmm3
 3c95c0d:	korb   %k4,%k2,%k6
 3c95c11:	korb   %k5,%k0,%k5
 3c95c15:	kandb  %k1,%k6,%k2
 3c95c19:	korb   %k6,%k5,%k5
 3c95c1d:	vpbroadcastq -0x384f627(%rip),%zmm1{%k2}        # 446600 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95c27:	kandb  %k1,%k5,%k5
 3c95c2b:	kmovd  %k5,%r10d
 3c95c2f:	cmp    %al,%r10b
 3c95c32:	jne    3c95cc0 <foreign_debug_check_mixed_batch+0x130>
 3c95c38:	vpbroadcastq 0x10(%rsi),%zmm5
 3c95c3f:	vpsubq %zmm0,%zmm5,%zmm6
 3c95c45:	vpcmpnltuq %zmm0,%zmm5,%k5
 3c95c4c:	vpcmpleuq %zmm6,%zmm1,%k5{%k5}
 3c95c53:	kandb  %k1,%k5,%k5
 3c95c57:	kmovd  %k5,%r10d
 3c95c5b:	cmp    %al,%r10b
 3c95c5e:	jne    3c95cc0 <foreign_debug_check_mixed_batch+0x130>
 3c95c60:	mov    (%rsi),%r10
 3c95c63:	mov    0x80(%r10),%r10d
 3c95c6a:	vpbroadcastq %r10,%zmm5
 3c95c70:	vpcmpgtq %zmm4,%zmm5,%k5{%k1}
 3c95c76:	kmovd  %k5,%r10d
 3c95c7a:	cmp    %al,%r10b
 3c95c7d:	sete   %r11b
 3c95c81:	jne    3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c95c83:	test   %dil,%dil
 3c95c86:	je     3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c95c88:	cmp    $0xff,%dil
 3c95c8c:	jne    3c95eb4 <foreign_debug_check_mixed_batch+0x324>
 3c95c92:	vpbroadcastq %xmm4,%zmm3
 3c95c98:	vpcmpneqq %zmm3,%zmm4,%k5
 3c95c9f:	kmovd  %k5,%r10d
 3c95ca3:	test   %r10b,%r10b
 3c95ca6:	jne    3c95eb4 <foreign_debug_check_mixed_batch+0x324>
 3c95cac:	mov    0xc(%rdx),%r10d
 3c95cb0:	mov    0x20(%rsi),%r11
 3c95cb4:	vpbroadcastq (%r11,%r10,8),%zmm3
 3c95cbb:	jmp    3c96042 <foreign_debug_check_mixed_batch+0x4b2>
 3c95cc0:	xor    %r11d,%r11d
 3c95cc3:	korb   %k0,%k4,%k4
 3c95cc7:	vpsrlq $0x3d,%zmm3,%zmm4
 3c95cce:	kandb  %k1,%k4,%k4
 3c95cd2:	kmovd  %k4,%r10d
 3c95cd6:	test   %r11b,%r11b
 3c95cd9:	je     3c95d7d <foreign_debug_check_mixed_batch+0x1ed>
 3c95cdf:	vpcmpeqq -0x384f6d9(%rip){1to8},%zmm4,%k4{%k3}        # 446610 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95ce9:	kmovd  %k4,%ebp
 3c95ced:	test   %bpl,%bpl
 3c95cf0:	je     3c95d7d <foreign_debug_check_mixed_batch+0x1ed>
 3c95cf6:	vpsrlq $0x20,%zmm3,%zmm5
 3c95cfd:	vpandq -0x384f6ef(%rip){1to8},%zmm5,%zmm6        # 446618 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d07:	movzbl %bpl,%r11d
 3c95d0b:	tzcnt  %r11d,%r11d
 3c95d10:	vpbroadcastq %r11,%zmm5
 3c95d16:	vpermq %zmm6,%zmm5,%zmm5
 3c95d1c:	vpcmpeqq %zmm5,%zmm6,%k5{%k4}
 3c95d22:	kmovd  %k5,%r11d
 3c95d26:	cmp    %bpl,%r11b
 3c95d29:	jne    3c95df8 <foreign_debug_check_mixed_batch+0x268>
 3c95d2f:	vpandq -0x384f709(%rip){1to8},%zmm3,%zmm7        # 446630 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95d39:	vptestmq -0x384f723(%rip){1to8},%zmm3,%k5{%k4}        # 446620 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d43:	mov    0x30(%rsi),%r11
 3c95d47:	vmovq  %xmm5,%r14
 3c95d4c:	lea    (%r14,%r14,4),%r14
 3c95d50:	shl    $0x4,%r14
 3c95d54:	vpaddq %zmm2,%zmm7,%zmm6
 3c95d5a:	vmovdqa64 %zmm7,%zmm6{%k5}
 3c95d60:	vpcmpleuq 0x10(%r11,%r14,1){1to8},%zmm6,%k4{%k4}
 3c95d69:	kmovd  %k4,%r11d
 3c95d6d:	cmp    %bpl,%r11b
 3c95d70:	jne    3c95df8 <foreign_debug_check_mixed_batch+0x268>
 3c95d76:	and    %r10b,%bpl
 3c95d79:	je     3c95d82 <foreign_debug_check_mixed_batch+0x1f2>
 3c95d7b:	jmp    3c95df8 <foreign_debug_check_mixed_batch+0x268>
 3c95d7d:	test   %r11b,%r11b
 3c95d80:	je     3c95df8 <foreign_debug_check_mixed_batch+0x268>
 3c95d82:	vpcmpeqq -0x384f7b4(%rip){1to8},%zmm4,%k4{%k3}        # 4465d8 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95d8c:	vpcmpeqq -0x384f79e(%rip){1to8},%zmm4,%k3{%k3}        # 4465f8 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95d96:	kmovd  %k4,%r11d
 3c95d9a:	kmovd  %k3,%ebp
 3c95d9e:	and    %r11b,%r10b
 3c95da1:	or     %bpl,%r10b
 3c95da4:	jne    3c95df8 <foreign_debug_check_mixed_batch+0x268>
 3c95da6:	vpandq -0x384f7a8(%rip){1to8},%zmm3,%zmm3        # 446608 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95db0:	not    %dil
 3c95db3:	kmovd  %k2,%r10d
 3c95db7:	kandb  %k1,%k0,%k1
 3c95dbb:	kmovd  %edi,%k2
 3c95dbf:	or     %r11b,%dil
 3c95dc2:	mov    %r10d,%r11d
 3c95dc5:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c95dcb:	not    %r11b
 3c95dce:	and    %al,%dil
 3c95dd1:	and    %r11b,%dil
 3c95dd4:	vpaddq %zmm2,%zmm3,%zmm4{%k4}
 3c95dda:	vpaddq -0x384f7bc(%rip){1to8},%zmm4,%zmm4{%k1}        # 446628 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95de4:	vpcmpnleuq -0x384f7bf(%rip){1to8},%zmm4,%k0        # 446630 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95def:	kmovd  %k0,%r11d
 3c95df3:	test   %dil,%r11b
 3c95df6:	je     3c95e3b <foreign_debug_check_mixed_batch+0x2ab>
 3c95df8:	mov    %r8d,%eax
 3c95dfb:	add    %rcx,%rax
 3c95dfe:	lea    0x18(%rsp),%rdi
 3c95e03:	mov    %rcx,%rdx
 3c95e06:	mov    %r9,%r8
 3c95e09:	mov    %rax,%rcx
 3c95e0c:	vzeroupper
 3c95e0f:	call   3c951e0 <foreign_debug_check>
 3c95e14:	vmovdqu 0x28(%rsp),%ymm1
 3c95e1a:	vmovdqu 0x18(%rsp),%ymm0
 3c95e20:	vmovdqu %ymm1,0x10(%rbx)
 3c95e25:	vmovdqu %ymm0,(%rbx)
 3c95e29:	add    $0x48,%rsp
 3c95e2d:	pop    %rbx
 3c95e2e:	pop    %r12
 3c95e30:	pop    %r13
 3c95e32:	pop    %r14
 3c95e34:	pop    %r15
 3c95e36:	pop    %rbp
 3c95e37:	vzeroupper
 3c95e3a:	ret
 3c95e3b:	vmovdqa64 -0x3857945(%rip),%zmm2        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e45:	vpaddq %zmm0,%zmm1,%zmm1
 3c95e4b:	dec    %r8d
 3c95e4e:	shr    $1,%al
 3c95e50:	mov    (%rdx),%rsi
 3c95e53:	lea    (%r8,%r8,2),%rdi
 3c95e57:	mov    (%rdx,%rdi,8),%rdx
 3c95e5b:	vpermq %zmm0,%zmm2,%zmm0
 3c95e61:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e68:	kmovd  %k0,%ecx
 3c95e6c:	and    %al,%cl
 3c95e6e:	cmpq   $0xffffffffffffffff,(%r9)
 3c95e72:	jne    3c95e77 <foreign_debug_check_mixed_batch+0x2e7>
 3c95e74:	mov    %rsi,(%r9)
 3c95e77:	movzbl %r10b,%edi
 3c95e7b:	xor    %r10d,%r10d
 3c95e7e:	bt     %r8d,%edi
 3c95e82:	mov    $0xffffffffffffffff,%r8
 3c95e89:	setb   %r10b
 3c95e8d:	lea    0x4(%rdx,%r10,4),%rdx
 3c95e92:	mov    0x8(%r9),%r10
 3c95e96:	cmp    %r10,%rsi
 3c95e99:	cmovb  %r8,%rdx
 3c95e9d:	cmp    %cl,%al
 3c95e9f:	cmovne %r8,%rdx
 3c95ea3:	cmp    $0xffffffffffffffff,%r10
 3c95ea7:	cmove  %r10,%rdx
 3c95eab:	mov    %rdx,0x8(%r9)
 3c95eaf:	jmp    3c95e29 <foreign_debug_check_mixed_batch+0x299>
 3c95eb4:	mov    0x20(%rsi),%r10
 3c95eb8:	cmp    $0xff,%dil
 3c95ebc:	je     3c95ec9 <foreign_debug_check_mixed_batch+0x339>
 3c95ebe:	test   $0x1,%dil
 3c95ec2:	jne    3c95f3b <foreign_debug_check_mixed_batch+0x3ab>
 3c95ec4:	xor    %r14d,%r14d
 3c95ec7:	jmp    3c95f43 <foreign_debug_check_mixed_batch+0x3b3>
 3c95ec9:	mov    $0x410,%r11w
 3c95ece:	vmovdqa -0x384e316(%rip),%ymm7        # 447bc0 <foreign_order_sort.masks8+0x12f0>
 3c95ed6:	vmovdqa -0x384e33e(%rip),%ymm3        # 447ba0 <foreign_order_sort.masks8+0x12d0>
 3c95ede:	kmovd  %r11d,%k5
 3c95ee3:	mov    $0x4104,%r11w
 3c95ee8:	vmovdqu32 0x8c(%rdx),%zmm4{%k5}{z}
 3c95ef2:	kmovd  %r11d,%k5
 3c95ef7:	mov    $0x1041,%r11w
 3c95efc:	vmovdqu32 0x4c(%rdx),%zmm5{%k5}{z}
 3c95f06:	kmovd  %r11d,%k5
 3c95f0b:	vmovdqu32 0xc(%rdx),%zmm6{%k5}{z}
 3c95f15:	kxnorb %k0,%k0,%k5
 3c95f19:	vpermi2d %zmm5,%zmm6,%zmm7
 3c95f1f:	vpermt2d %zmm4,%zmm3,%zmm7
 3c95f25:	vpxor  %xmm3,%xmm3,%xmm3
 3c95f29:	vpmovzxdq %ymm7,%zmm4
 3c95f2f:	vpgatherqq (%r10,%zmm4,8),%zmm3{%k5}
 3c95f36:	jmp    3c96042 <foreign_debug_check_mixed_batch+0x4b2>
 3c95f3b:	mov    0xc(%rdx),%r11d
 3c95f3f:	mov    (%r10,%r11,8),%r14
 3c95f43:	test   $0x2,%dil
 3c95f47:	jne    3c95f4e <foreign_debug_check_mixed_batch+0x3be>
 3c95f49:	xor    %r15d,%r15d
 3c95f4c:	jmp    3c95f56 <foreign_debug_check_mixed_batch+0x3c6>
 3c95f4e:	mov    0x24(%rdx),%r11d
 3c95f52:	mov    (%r10,%r11,8),%r15
 3c95f56:	test   $0x4,%dil
 3c95f5a:	jne    3c95f61 <foreign_debug_check_mixed_batch+0x3d1>
 3c95f5c:	xor    %r12d,%r12d
 3c95f5f:	jmp    3c95f69 <foreign_debug_check_mixed_batch+0x3d9>
 3c95f61:	mov    0x3c(%rdx),%r11d
 3c95f65:	mov    (%r10,%r11,8),%r12
 3c95f69:	test   $0x8,%dil
 3c95f6d:	jne    3c95f74 <foreign_debug_check_mixed_batch+0x3e4>
 3c95f6f:	xor    %r13d,%r13d
 3c95f72:	jmp    3c95f7c <foreign_debug_check_mixed_batch+0x3ec>
 3c95f74:	mov    0x54(%rdx),%r11d
 3c95f78:	mov    (%r10,%r11,8),%r13
 3c95f7c:	test   $0x10,%dil
 3c95f80:	jne    3c95f8d <foreign_debug_check_mixed_batch+0x3fd>
 3c95f82:	movq   $0x0,0x8(%rsp)
 3c95f8b:	jmp    3c95f9a <foreign_debug_check_mixed_batch+0x40a>
 3c95f8d:	mov    0x6c(%rdx),%r11d
 3c95f91:	mov    (%r10,%r11,8),%r11
 3c95f95:	mov    %r11,0x8(%rsp)
 3c95f9a:	test   $0x20,%dil
 3c95f9e:	jne    3c95fa4 <foreign_debug_check_mixed_batch+0x414>
 3c95fa0:	xor    %ebp,%ebp
 3c95fa2:	jmp    3c95faf <foreign_debug_check_mixed_batch+0x41f>
 3c95fa4:	mov    0x84(%rdx),%r11d
 3c95fab:	mov    (%r10,%r11,8),%rbp
 3c95faf:	test   $0x40,%dil
 3c95fb3:	jne    3c95fba <foreign_debug_check_mixed_batch+0x42a>
 3c95fb5:	xor    %r11d,%r11d
 3c95fb8:	jmp    3c95fc5 <foreign_debug_check_mixed_batch+0x435>
 3c95fba:	mov    0x9c(%rdx),%r11d
 3c95fc1:	mov    (%r10,%r11,8),%r11
 3c95fc5:	test   %dil,%dil
 3c95fc8:	js     3c95fcf <foreign_debug_check_mixed_batch+0x43f>
 3c95fca:	xor    %r10d,%r10d
 3c95fcd:	jmp    3c95ff6 <foreign_debug_check_mixed_batch+0x466>
 3c95fcf:	mov    %r13,0x10(%rsp)
 3c95fd4:	mov    %r12,%r13
 3c95fd7:	mov    %r15,%r12
 3c95fda:	mov    %r14,%r15
 3c95fdd:	mov    0xb4(%rdx),%r14d
 3c95fe4:	mov    (%r10,%r14,8),%r10
 3c95fe8:	mov    %r15,%r14
 3c95feb:	mov    %r12,%r15
 3c95fee:	mov    %r13,%r12
 3c95ff1:	mov    0x10(%rsp),%r13
 3c95ff6:	vmovq  0x8(%rsp),%xmm5
 3c95ffc:	vmovq  %r10,%xmm3
 3c96001:	vmovq  %r11,%xmm4
 3c96006:	vmovq  %r14,%xmm6
 3c9600b:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c9600f:	vmovq  %rbp,%xmm4
 3c96014:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c96018:	vmovq  %r12,%xmm5
 3c9601d:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c96023:	vmovq  %r13,%xmm4
 3c96028:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c9602c:	vmovq  %r15,%xmm5
 3c96031:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c96035:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c9603b:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c96042:	mov    $0x1,%r11b
 3c96045:	jmp    3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c9604a:	int3
 3c9604b:	int3
 3c9604c:	int3
 3c9604d:	int3
 3c9604e:	int3
 3c9604f:	int3
