0000000003c95bc0 <foreign_debug_check_mixed_batch>:
 3c95bc0:	push   %rbp
 3c95bc1:	push   %r15
 3c95bc3:	push   %r14
 3c95bc5:	push   %r13
 3c95bc7:	push   %r12
 3c95bc9:	push   %rbx
 3c95bca:	sub    $0x1f8,%rsp
 3c95bd1:	vmovdqa64 %zmm0,%zmm6
 3c95bd7:	vpandq -0x384f529(%rip){1to8},%zmm1,%zmm0        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95be1:	vpbroadcastq -0x384f593(%rip),%zmm3        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95beb:	mov    $0xff,%eax
 3c95bf0:	vpbroadcastq -0x384f57a(%rip),%zmm9        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bfa:	vmovdqa64 %zmm1,%zmm8
 3c95c00:	vpsrlq $0x20,%zmm1,%zmm1
 3c95c07:	vmovdqa64 %zmm2,%zmm7
 3c95c0d:	bzhi   %edx,%eax,%ebp
 3c95c12:	kmovd  %ebp,%k3
 3c95c16:	vptestmq %zmm1,%zmm1,%k5{%k3}
 3c95c1c:	vpsllvq %zmm0,%zmm3,%zmm10
 3c95c22:	kmovd  %k5,%r14d
 3c95c26:	vpxor  %xmm0,%xmm0,%xmm0
 3c95c2a:	vptestmq -0x384f5d4(%rip){1to8},%zmm10,%k0{%k3}        # 446660 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c34:	vptestmq -0x384f5d6(%rip){1to8},%zmm10,%k4{%k3}        # 446668 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c3e:	kmovd  %k0,%eax
 3c95c42:	vptestmq -0x384f5dc(%rip){1to8},%zmm10,%k0{%k3}        # 446670 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c4c:	vpbroadcastq -0x384f5ce(%rip),%zmm9{%k4}        # 446688 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c56:	kmovd  %k0,%r15d
 3c95c5a:	cmp    %bpl,%al
 3c95c5d:	jne    3c95ceb <foreign_debug_check_mixed_batch+0x12b>
 3c95c63:	vpbroadcastq 0x10(%rdi),%zmm2
 3c95c6a:	vpsubq %zmm6,%zmm2,%zmm3
 3c95c70:	vpcmpnltuq %zmm6,%zmm2,%k1
 3c95c77:	vpcmpleuq %zmm3,%zmm9,%k0{%k1}
 3c95c7e:	kandb  %k3,%k0,%k0
 3c95c82:	kmovd  %k0,%eax
 3c95c86:	cmp    %bpl,%al
 3c95c89:	jne    3c95ceb <foreign_debug_check_mixed_batch+0x12b>
 3c95c8b:	mov    (%rdi),%rax
 3c95c8e:	vpxor  %xmm3,%xmm3,%xmm3
 3c95c92:	mov    0x80(%rax),%eax
 3c95c98:	vpbroadcastq %rax,%zmm2
 3c95c9e:	vpcmpgtq %zmm1,%zmm2,%k0{%k3}
 3c95ca4:	kmovd  %k0,%eax
 3c95ca8:	cmp    %bpl,%al
 3c95cab:	sete   %al
 3c95cae:	jne    3c95cf1 <foreign_debug_check_mixed_batch+0x131>
 3c95cb0:	test   %r14b,%r14b
 3c95cb3:	je     3c95cf1 <foreign_debug_check_mixed_batch+0x131>
 3c95cb5:	cmp    $0xff,%r14b
 3c95cb9:	jne    3c95e5b <foreign_debug_check_mixed_batch+0x29b>
 3c95cbf:	vpbroadcastq %xmm1,%zmm2
 3c95cc5:	vpcmpneqq %zmm2,%zmm1,%k0
 3c95ccc:	kmovd  %k0,%eax
 3c95cd0:	test   %al,%al
 3c95cd2:	jne    3c95e5b <foreign_debug_check_mixed_batch+0x29b>
 3c95cd8:	mov    0xc(%rsi),%eax
 3c95cdb:	mov    0x20(%rdi),%r8
 3c95cdf:	vpbroadcastq (%r8,%rax,8),%zmm3
 3c95ce6:	jmp    3c96094 <foreign_debug_check_mixed_batch+0x4d4>
 3c95ceb:	xor    %eax,%eax
 3c95ced:	vpxor  %xmm3,%xmm3,%xmm3
 3c95cf1:	mov    %r14d,%r8d
 3c95cf4:	vpsllq $0x3f,%zmm10,%zmm1
 3c95cfb:	vpsrlq $0x3d,%zmm3,%zmm4
 3c95d02:	vpcmpgtq %zmm1,%zmm0,%k0{%k3}
 3c95d08:	and    %bpl,%r8b
 3c95d0b:	kmovd  %k0,%r12d
 3c95d0f:	kmovd  %r8d,%k6
 3c95d14:	test   %al,%al
 3c95d16:	je     3c95dbc <foreign_debug_check_mixed_batch+0x1fc>
 3c95d1c:	vpcmpeqq -0x384f68e(%rip){1to8},%zmm4,%k1{%k6}        # 446698 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d26:	kmovd  %k1,%r13d
 3c95d2a:	test   %r13b,%r13b
 3c95d2d:	je     3c95dbc <foreign_debug_check_mixed_batch+0x1fc>
 3c95d33:	vpandq -0x384f685(%rip){1to8},%zmm3,%zmm2        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d3d:	vpsrlq $0x20,%zmm3,%zmm0
 3c95d44:	vptestmq -0x384f6ae(%rip){1to8},%zmm3,%k2{%k1}        # 4466a0 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d4e:	vpandq -0x384f6b0(%rip){1to8},%zmm0,%zmm0        # 4466a8 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d58:	movzbl %r13b,%eax
 3c95d5c:	mov    0x30(%rdi),%r9
 3c95d60:	tzcnt  %eax,%eax
 3c95d64:	vpbroadcastq %rax,%zmm5
 3c95d6a:	vpaddq %zmm7,%zmm2,%zmm1
 3c95d70:	vmovdqa64 %zmm2,%zmm1{%k2}
 3c95d76:	vpermq %zmm0,%zmm5,%zmm2
 3c95d7c:	vmovq  %xmm2,%r8
 3c95d81:	vpcmpeqq %zmm2,%zmm0,%k0{%k1}
 3c95d87:	lea    (%r8,%r8,4),%r8
 3c95d8b:	kmovd  %k0,%eax
 3c95d8f:	shl    $0x4,%r8
 3c95d93:	vpcmpleuq 0x10(%r9,%r8,1){1to8},%zmm1,%k0{%k1}
 3c95d9c:	kmovd  %k0,%ebx
 3c95da0:	cmp    %r13b,%al
 3c95da3:	jne    3c960b8 <foreign_debug_check_mixed_batch+0x4f8>
 3c95da9:	cmp    %r13b,%bl
 3c95dac:	jne    3c95e3f <foreign_debug_check_mixed_batch+0x27f>
 3c95db2:	and    %r15b,%r13b
 3c95db5:	je     3c95dc0 <foreign_debug_check_mixed_batch+0x200>
 3c95db7:	jmp    3c95e3f <foreign_debug_check_mixed_batch+0x27f>
 3c95dbc:	test   %al,%al
 3c95dbe:	je     3c95e3f <foreign_debug_check_mixed_batch+0x27f>
 3c95dc0:	vpcmpeqq -0x384f74a(%rip){1to8},%zmm4,%k0        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95dca:	ktestb %k0,%k5
 3c95dce:	jne    3c95e3f <foreign_debug_check_mixed_batch+0x27f>
 3c95dd0:	vpcmpeqq -0x384f782(%rip){1to8},%zmm4,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95dda:	kmovd  %k1,%r8d
 3c95dde:	test   %r15b,%r8b
 3c95de1:	jne    3c95e3f <foreign_debug_check_mixed_batch+0x27f>
 3c95de3:	vpandq -0x384f75d(%rip){1to8},%zmm3,%zmm0        # 446690 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95ded:	vptestmq -0x384f77f(%rip){1to8},%zmm10,%k2{%k3}        # 446678 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95df7:	not    %r14b
 3c95dfa:	kmovd  %k4,%eax
 3c95dfe:	kmovd  %r14d,%k3
 3c95e03:	or     %r8b,%r14b
 3c95e06:	mov    %eax,%r8d
 3c95e09:	vmovdqa64 %zmm7,%zmm1{%k3}{z}
 3c95e0f:	or     %r12b,%r8b
 3c95e12:	and    %bpl,%r14b
 3c95e15:	not    %r8b
 3c95e18:	and    %r8b,%r14b
 3c95e1b:	vpaddq %zmm7,%zmm0,%zmm1{%k1}
 3c95e21:	vpaddq -0x384f77b(%rip){1to8},%zmm1,%zmm1{%k2}        # 4466b0 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e2b:	vpcmpnleuq -0x384f77e(%rip){1to8},%zmm1,%k0        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e36:	kmovd  %k0,%r8d
 3c95e3a:	test   %r14b,%r8b
 3c95e3d:	je     3c95ea3 <foreign_debug_check_mixed_batch+0x2e3>
 3c95e3f:	test   %r12b,%r12b
 3c95e42:	jne    3c95e7b <foreign_debug_check_mixed_batch+0x2bb>
 3c95e44:	xor    %eax,%eax
 3c95e46:	add    $0x1f8,%rsp
 3c95e4d:	pop    %rbx
 3c95e4e:	pop    %r12
 3c95e50:	pop    %r13
 3c95e52:	pop    %r14
 3c95e54:	pop    %r15
 3c95e56:	pop    %rbp
 3c95e57:	vzeroupper
 3c95e5a:	ret
 3c95e5b:	mov    0x20(%rdi),%rax
 3c95e5f:	cmp    $0xff,%r14b
 3c95e63:	je     3c95f29 <foreign_debug_check_mixed_batch+0x369>
 3c95e69:	test   $0x1,%r14b
 3c95e6d:	jne    3c95f9b <foreign_debug_check_mixed_batch+0x3db>
 3c95e73:	xor    %r8d,%r8d
 3c95e76:	jmp    3c95fa3 <foreign_debug_check_mixed_batch+0x3e3>
 3c95e7b:	vmovdqa64 %zmm6,%zmm0
 3c95e81:	vmovdqa64 %zmm8,%zmm1
 3c95e87:	vmovdqa64 %zmm7,%zmm2
 3c95e8d:	add    $0x1f8,%rsp
 3c95e94:	pop    %rbx
 3c95e95:	pop    %r12
 3c95e97:	pop    %r13
 3c95e99:	pop    %r14
 3c95e9b:	pop    %r15
 3c95e9d:	pop    %rbp
 3c95e9e:	jmp    3c96230 <foreign_debug_check_skipping_batch>
 3c95ea3:	vpaddq %zmm6,%zmm9,%zmm1
 3c95ea9:	test   %r12b,%r12b
 3c95eac:	jne    3c9609b <foreign_debug_check_mixed_batch+0x4db>
 3c95eb2:	vmovdqa64 -0x38579bc(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95ebc:	dec    %edx
 3c95ebe:	shr    $1,%ebp
 3c95ec0:	mov    (%rsi),%r8
 3c95ec3:	lea    (%rdx,%rdx,2),%r9
 3c95ec7:	mov    (%rsi,%r9,8),%rsi
 3c95ecb:	vpermq %zmm6,%zmm0,%zmm0
 3c95ed1:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95ed8:	kmovd  %k0,%edi
 3c95edc:	and    %bpl,%dil
 3c95edf:	cmpq   $0xffffffffffffffff,(%rcx)
 3c95ee3:	jne    3c95ee8 <foreign_debug_check_mixed_batch+0x328>
 3c95ee5:	mov    %r8,(%rcx)
 3c95ee8:	movzbl %al,%eax
 3c95eeb:	xor    %r9d,%r9d
 3c95eee:	bt     %edx,%eax
 3c95ef1:	setb   %r9b
 3c95ef5:	lea    0x4(%rsi,%r9,4),%rax
 3c95efa:	mov    0x8(%rcx),%r9
 3c95efe:	movzbl %dil,%esi
 3c95f02:	mov    $0xffffffffffffffff,%rdi
 3c95f09:	cmp    %r9,%r8
 3c95f0c:	cmovb  %rdi,%rax
 3c95f10:	cmp    %esi,%ebp
 3c95f12:	cmovne %rdi,%rax
 3c95f16:	cmp    $0xffffffffffffffff,%r9
 3c95f1a:	cmove  %r9,%rax
 3c95f1e:	mov    %rax,0x8(%rcx)
 3c95f22:	mov    $0x1,%al
 3c95f24:	jmp    3c95e46 <foreign_debug_check_mixed_batch+0x286>
 3c95f29:	mov    $0x410,%r8w
 3c95f2e:	vmovdqa -0x384e256(%rip),%ymm5        # 447ce0 <foreign_order_sort.masks8+0x1300>
 3c95f36:	vmovdqa -0x384e27e(%rip),%ymm1        # 447cc0 <foreign_order_sort.masks8+0x12e0>
 3c95f3e:	kmovd  %r8d,%k1
 3c95f43:	mov    $0x4104,%r8w
 3c95f48:	vmovdqu32 0x8c(%rsi),%zmm2{%k1}{z}
 3c95f52:	kmovd  %r8d,%k1
 3c95f57:	mov    $0x1041,%r8w
 3c95f5c:	vmovdqu32 0x4c(%rsi),%zmm3{%k1}{z}
 3c95f66:	kmovd  %r8d,%k1
 3c95f6b:	vmovdqu32 0xc(%rsi),%zmm4{%k1}{z}
 3c95f75:	kxnorb %k0,%k0,%k1
 3c95f79:	vpermi2d %zmm3,%zmm4,%zmm5
 3c95f7f:	vpxor  %xmm3,%xmm3,%xmm3
 3c95f83:	vpermt2d %zmm2,%zmm1,%zmm5
 3c95f89:	vpmovzxdq %ymm5,%zmm1
 3c95f8f:	vpgatherqq (%rax,%zmm1,8),%zmm3{%k1}
 3c95f96:	jmp    3c96094 <foreign_debug_check_mixed_batch+0x4d4>
 3c95f9b:	mov    0xc(%rsi),%r8d
 3c95f9f:	mov    (%rax,%r8,8),%r8
 3c95fa3:	test   $0x2,%r14b
 3c95fa7:	jne    3c95fae <foreign_debug_check_mixed_batch+0x3ee>
 3c95fa9:	xor    %r9d,%r9d
 3c95fac:	jmp    3c95fb6 <foreign_debug_check_mixed_batch+0x3f6>
 3c95fae:	mov    0x24(%rsi),%r9d
 3c95fb2:	mov    (%rax,%r9,8),%r9
 3c95fb6:	test   $0x4,%r14b
 3c95fba:	jne    3c95fc1 <foreign_debug_check_mixed_batch+0x401>
 3c95fbc:	xor    %r10d,%r10d
 3c95fbf:	jmp    3c95fc9 <foreign_debug_check_mixed_batch+0x409>
 3c95fc1:	mov    0x3c(%rsi),%r10d
 3c95fc5:	mov    (%rax,%r10,8),%r10
 3c95fc9:	test   $0x8,%r14b
 3c95fcd:	jne    3c95fd4 <foreign_debug_check_mixed_batch+0x414>
 3c95fcf:	xor    %r11d,%r11d
 3c95fd2:	jmp    3c95fdc <foreign_debug_check_mixed_batch+0x41c>
 3c95fd4:	mov    0x54(%rsi),%r11d
 3c95fd8:	mov    (%rax,%r11,8),%r11
 3c95fdc:	test   $0x10,%r14b
 3c95fe0:	jne    3c95fe6 <foreign_debug_check_mixed_batch+0x426>
 3c95fe2:	xor    %ebx,%ebx
 3c95fe4:	jmp    3c95fed <foreign_debug_check_mixed_batch+0x42d>
 3c95fe6:	mov    0x6c(%rsi),%ebx
 3c95fe9:	mov    (%rax,%rbx,8),%rbx
 3c95fed:	test   $0x20,%r14b
 3c95ff1:	jne    3c95ff8 <foreign_debug_check_mixed_batch+0x438>
 3c95ff3:	xor    %r12d,%r12d
 3c95ff6:	jmp    3c96003 <foreign_debug_check_mixed_batch+0x443>
 3c95ff8:	mov    0x84(%rsi),%r12d
 3c95fff:	mov    (%rax,%r12,8),%r12
 3c96003:	test   $0x40,%r14b
 3c96007:	jne    3c9600e <foreign_debug_check_mixed_batch+0x44e>
 3c96009:	xor    %r13d,%r13d
 3c9600c:	jmp    3c96019 <foreign_debug_check_mixed_batch+0x459>
 3c9600e:	mov    0x9c(%rsi),%r13d
 3c96015:	mov    (%rax,%r13,8),%r13
 3c96019:	test   %r14b,%r14b
 3c9601c:	js     3c96022 <foreign_debug_check_mixed_batch+0x462>
 3c9601e:	xor    %eax,%eax
 3c96020:	jmp    3c96049 <foreign_debug_check_mixed_batch+0x489>
 3c96022:	mov    %r11,0x10(%rsp)
 3c96027:	mov    %r10,%r11
 3c9602a:	mov    %r9,%r10
 3c9602d:	mov    %r8,%r9
 3c96030:	mov    0xb4(%rsi),%r8d
 3c96037:	mov    (%rax,%r8,8),%rax
 3c9603b:	mov    %r9,%r8
 3c9603e:	mov    %r10,%r9
 3c96041:	mov    %r11,%r10
 3c96044:	mov    0x10(%rsp),%r11
 3c96049:	vmovq  %rax,%xmm1
 3c9604e:	vmovq  %r13,%xmm2
 3c96053:	vmovq  %rbx,%xmm3
 3c96058:	vmovq  %r8,%xmm4
 3c9605d:	vpunpcklqdq %xmm1,%xmm2,%xmm1
 3c96061:	vmovq  %r12,%xmm2
 3c96066:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c9606a:	vmovq  %r10,%xmm3
 3c9606f:	vinserti128 $0x1,%xmm1,%ymm2,%ymm1
 3c96075:	vmovq  %r11,%xmm2
 3c9607a:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c9607e:	vmovq  %r9,%xmm3
 3c96083:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c96087:	vinserti128 $0x1,%xmm2,%ymm3,%ymm2
 3c9608d:	vinserti64x4 $0x1,%ymm1,%zmm2,%zmm3
 3c96094:	mov    $0x1,%al
 3c96096:	jmp    3c95cf1 <foreign_debug_check_mixed_batch+0x131>
 3c9609b:	not    %r12b
 3c9609e:	mov    %rcx,%rdi
 3c960a1:	vmovdqa64 %zmm6,%zmm0
 3c960a7:	and    %bpl,%r12b
 3c960aa:	movzbl %r12b,%esi
 3c960ae:	call   3c96809 <foreign_debug_checked_fields>
 3c960b3:	jmp    3c95f22 <foreign_debug_check_mixed_batch+0x362>
 3c960b8:	mov    %rdi,0x10(%rsp)
 3c960bd:	and    %al,%bl
 3c960bf:	not    %al
 3c960c1:	mov    0x10(%rsp),%rdi
 3c960c6:	and    %r13b,%al
 3c960c9:	mov    %rsi,0x28(%rsp)
 3c960ce:	mov    %rcx,0x20(%rsp)
 3c960d3:	mov    %rdx,0x18(%rsp)
 3c960d8:	vmovdqu64 %zmm6,0x1b0(%rsp)
 3c960e3:	vmovdqu64 %zmm7,0x170(%rsp)
 3c960ee:	vmovdqu64 %zmm8,0x130(%rsp)
 3c960f9:	vmovdqu64 %zmm9,0xf0(%rsp)
 3c96104:	vmovdqu64 %zmm10,0xb0(%rsp)
 3c9610f:	kmovw  %k3,0xe(%rsp)
 3c96115:	kmovw  %k4,0xc(%rsp)
 3c9611b:	kmovw  %k5,0xa(%rsp)
 3c96121:	vmovdqu64 %zmm3,0x70(%rsp)
 3c9612c:	vmovdqu64 %zmm4,0x30(%rsp)
 3c96137:	kmovw  %k6,0x8(%rsp)
 3c9613d:	movzbl %al,%eax
 3c96140:	mov    %eax,%esi
 3c96142:	call   3c961d2 <foreign_debug_strings_further>
 3c96147:	vmovdqu64 0x30(%rsp),%zmm4
 3c96152:	vmovdqu64 0x70(%rsp),%zmm3
 3c9615d:	vmovdqu64 0xb0(%rsp),%zmm10
 3c96168:	vmovdqu64 0xf0(%rsp),%zmm9
 3c96173:	vmovdqu64 0x130(%rsp),%zmm8
 3c9617e:	vmovdqu64 0x170(%rsp),%zmm7
 3c96189:	vmovdqu64 0x1b0(%rsp),%zmm6
 3c96194:	kmovw  0x8(%rsp),%k6
 3c9619a:	kmovw  0xa(%rsp),%k5
 3c961a0:	kmovw  0xc(%rsp),%k4
 3c961a6:	kmovw  0xe(%rsp),%k3
 3c961ac:	mov    0x10(%rsp),%rdi
 3c961b1:	mov    0x28(%rsp),%rsi
 3c961b6:	mov    0x18(%rsp),%rdx
 3c961bb:	mov    0x20(%rsp),%rcx
 3c961c0:	or     %bl,%al
 3c961c2:	mov    %eax,%ebx
 3c961c4:	cmp    %r13b,%bl
 3c961c7:	je     3c95db2 <foreign_debug_check_mixed_batch+0x1f2>
 3c961cd:	jmp    3c95e3f <foreign_debug_check_mixed_batch+0x27f>
