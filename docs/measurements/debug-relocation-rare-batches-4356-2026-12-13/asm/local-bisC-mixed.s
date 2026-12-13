0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x58,%rsp
 3c95b9e:	vpandq -0x384f538(%rip){1to8},%zmm1,%zmm5        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95ba8:	mov    $0xff,%eax
 3c95bad:	vpsrlq $0x20,%zmm1,%zmm4
 3c95bb4:	vpbroadcastq -0x384f586(%rip),%zmm1        # 446638 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95bbe:	vpxor  %xmm3,%xmm3,%xmm3
 3c95bc2:	vmovdqu %ymm3,0x10(%rdi)
 3c95bc7:	vmovdqu %ymm3,(%rdi)
 3c95bcb:	mov    %rdi,%rbx
 3c95bce:	vpxor  %xmm3,%xmm3,%xmm3
 3c95bd2:	vpcmpeqq -0x384f5c4(%rip){1to8},%zmm5,%k2        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bdc:	vpcmpeqq -0x384f5be(%rip){1to8},%zmm5,%k4        # 446628 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95be6:	bzhi   %r8d,%eax,%eax
 3c95beb:	vpcmpeqq -0x384f5d5(%rip){1to8},%zmm5,%k6        # 446620 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95bf5:	kmovd  %eax,%k1
 3c95bf9:	vptestmq %zmm4,%zmm4,%k3{%k1}
 3c95bff:	vptestnmq %zmm5,%zmm5,%k5
 3c95c05:	kmovd  %k3,%r11d
 3c95c09:	kandb  %k1,%k5,%k0
 3c95c0d:	korb   %k4,%k2,%k7
 3c95c11:	kmovd  %k0,%r10d
 3c95c15:	vpcmpeqq -0x384f5ef(%rip){1to8},%zmm5,%k0        # 446630 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c1f:	kandb  %k1,%k7,%k2
 3c95c23:	vpbroadcastq -0x384f5ed(%rip),%zmm1{%k2}        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95c2d:	mov    %r10d,%edi
 3c95c30:	not    %dil
 3c95c33:	and    %al,%dil
 3c95c36:	korb   %k6,%k0,%k6
 3c95c3a:	korb   %k7,%k6,%k6
 3c95c3e:	korb   %k6,%k5,%k6
 3c95c42:	kandb  %k1,%k6,%k6
 3c95c46:	kmovd  %k6,%ebp
 3c95c4a:	cmp    %al,%bpl
 3c95c4d:	jne    3c95cdf <foreign_debug_check_mixed_batch+0x14f>
 3c95c53:	vpbroadcastq 0x10(%rsi),%zmm5
 3c95c5a:	vpsubq %zmm0,%zmm5,%zmm6
 3c95c60:	vpcmpnltuq %zmm0,%zmm5,%k6
 3c95c67:	vpcmpleuq %zmm6,%zmm1,%k6{%k6}
 3c95c6e:	korb   %k6,%k5,%k5
 3c95c72:	kandb  %k1,%k5,%k5
 3c95c76:	kmovd  %k5,%ebp
 3c95c7a:	cmp    %al,%bpl
 3c95c7d:	jne    3c95cdf <foreign_debug_check_mixed_batch+0x14f>
 3c95c7f:	mov    (%rsi),%r14
 3c95c82:	mov    0x80(%r14),%r14d
 3c95c89:	vpbroadcastq %r14,%zmm5
 3c95c8f:	vpcmpgtq %zmm4,%zmm5,%k5{%k1}
 3c95c95:	kmovd  %k5,%ebp
 3c95c99:	cmp    %al,%bpl
 3c95c9c:	sete   %r14b
 3c95ca0:	jne    3c95ce2 <foreign_debug_check_mixed_batch+0x152>
 3c95ca2:	test   %r11b,%r11b
 3c95ca5:	je     3c95ce2 <foreign_debug_check_mixed_batch+0x152>
 3c95ca7:	cmp    $0xff,%r11b
 3c95cab:	jne    3c95ee8 <foreign_debug_check_mixed_batch+0x358>
 3c95cb1:	vpbroadcastq %xmm4,%zmm3
 3c95cb7:	vpcmpneqq %zmm3,%zmm4,%k5
 3c95cbe:	kmovd  %k5,%ebp
 3c95cc2:	test   %bpl,%bpl
 3c95cc5:	jne    3c95ee8 <foreign_debug_check_mixed_batch+0x358>
 3c95ccb:	mov    0xc(%rdx),%r14d
 3c95ccf:	mov    0x20(%rsi),%r15
 3c95cd3:	vpbroadcastq (%r15,%r14,8),%zmm3
 3c95cda:	jmp    3c96081 <foreign_debug_check_mixed_batch+0x4f1>
 3c95cdf:	xor    %r14d,%r14d
 3c95ce2:	mov    %edi,%r15d
 3c95ce5:	korb   %k0,%k4,%k4
 3c95ce9:	vpsrlq $0x3d,%zmm3,%zmm4
 3c95cf0:	kandb  %k1,%k4,%k4
 3c95cf4:	and    %r11b,%r15b
 3c95cf7:	kmovd  %k4,%ebp
 3c95cfb:	kmovd  %r15d,%k4
 3c95d00:	test   %r14b,%r14b
 3c95d03:	je     3c95da7 <foreign_debug_check_mixed_batch+0x217>
 3c95d09:	vpcmpeqq -0x384f6c3(%rip){1to8},%zmm4,%k5{%k4}        # 446650 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95d13:	kmovd  %k5,%r15d
 3c95d17:	test   %r15b,%r15b
 3c95d1a:	je     3c95da7 <foreign_debug_check_mixed_batch+0x217>
 3c95d20:	vpsrlq $0x20,%zmm3,%zmm5
 3c95d27:	vpandq -0x384f6d9(%rip){1to8},%zmm5,%zmm6        # 446658 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d31:	movzbl %r15b,%r14d
 3c95d35:	tzcnt  %r14d,%r14d
 3c95d3a:	vpbroadcastq %r14,%zmm5
 3c95d40:	vpermq %zmm6,%zmm5,%zmm5
 3c95d46:	vpcmpeqq %zmm5,%zmm6,%k6{%k5}
 3c95d4c:	kmovd  %k6,%r14d
 3c95d50:	cmp    %r15b,%r14b
 3c95d53:	jne    3c95e23 <foreign_debug_check_mixed_batch+0x293>
 3c95d59:	vpandq -0x384f6f3(%rip){1to8},%zmm3,%zmm7        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95d63:	vptestmq -0x384f70d(%rip){1to8},%zmm3,%k6{%k5}        # 446660 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d6d:	mov    0x30(%rsi),%r14
 3c95d71:	vmovq  %xmm5,%r12
 3c95d76:	lea    (%r12,%r12,4),%r12
 3c95d7a:	shl    $0x4,%r12
 3c95d7e:	vpaddq %zmm2,%zmm7,%zmm6
 3c95d84:	vmovdqa64 %zmm7,%zmm6{%k6}
 3c95d8a:	vpcmpleuq 0x10(%r14,%r12,1){1to8},%zmm6,%k5{%k5}
 3c95d93:	kmovd  %k5,%r14d
 3c95d97:	cmp    %r15b,%r14b
 3c95d9a:	jne    3c95e23 <foreign_debug_check_mixed_batch+0x293>
 3c95da0:	and    %bpl,%r15b
 3c95da3:	je     3c95dac <foreign_debug_check_mixed_batch+0x21c>
 3c95da5:	jmp    3c95e23 <foreign_debug_check_mixed_batch+0x293>
 3c95da7:	test   %r14b,%r14b
 3c95daa:	je     3c95e23 <foreign_debug_check_mixed_batch+0x293>
 3c95dac:	vpcmpeqq -0x384f79e(%rip){1to8},%zmm4,%k4{%k4}        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95db6:	vpcmpeqq -0x384f788(%rip){1to8},%zmm4,%k3{%k3}        # 446638 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95dc0:	kmovd  %k4,%r14d
 3c95dc4:	kmovd  %k3,%r15d
 3c95dc8:	and    %r14b,%bpl
 3c95dcb:	or     %r15b,%bpl
 3c95dce:	jne    3c95e23 <foreign_debug_check_mixed_batch+0x293>
 3c95dd0:	vpandq -0x384f792(%rip){1to8},%zmm3,%zmm3        # 446648 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95dda:	not    %r11b
 3c95ddd:	kmovd  %k2,%ebp
 3c95de1:	kandb  %k1,%k0,%k1
 3c95de5:	kmovd  %r11d,%k2
 3c95dea:	or     %r14b,%r11b
 3c95ded:	mov    %ebp,%r14d
 3c95df0:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c95df6:	not    %r14b
 3c95df9:	and    %dil,%r14b
 3c95dfc:	and    %r11b,%r14b
 3c95dff:	vpaddq %zmm2,%zmm3,%zmm4{%k4}
 3c95e05:	vpaddq -0x384f7a7(%rip){1to8},%zmm4,%zmm4{%k1}        # 446668 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95e0f:	vpcmpnleuq -0x384f7aa(%rip){1to8},%zmm4,%k0        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e1a:	kmovd  %k0,%r11d
 3c95e1e:	test   %r14b,%r11b
 3c95e21:	je     3c95e66 <foreign_debug_check_mixed_batch+0x2d6>
 3c95e23:	mov    %r8d,%eax
 3c95e26:	add    %rcx,%rax
 3c95e29:	lea    0x28(%rsp),%rdi
 3c95e2e:	mov    %rcx,%rdx
 3c95e31:	mov    %r9,%r8
 3c95e34:	mov    %rax,%rcx
 3c95e37:	vzeroupper
 3c95e3a:	call   3c951e0 <foreign_debug_check>
 3c95e3f:	vmovdqu 0x38(%rsp),%ymm1
 3c95e45:	vmovdqu 0x28(%rsp),%ymm0
 3c95e4b:	vmovdqu %ymm1,0x10(%rbx)
 3c95e50:	vmovdqu %ymm0,(%rbx)
 3c95e54:	add    $0x58,%rsp
 3c95e58:	pop    %rbx
 3c95e59:	pop    %r12
 3c95e5b:	pop    %r13
 3c95e5d:	pop    %r14
 3c95e5f:	pop    %r15
 3c95e61:	pop    %rbp
 3c95e62:	vzeroupper
 3c95e65:	ret
 3c95e66:	vpaddq %zmm0,%zmm1,%zmm1
 3c95e6c:	test   %r10b,%r10b
 3c95e6f:	jne    3c96089 <foreign_debug_check_mixed_batch+0x4f9>
 3c95e75:	vmovdqa64 -0x385797f(%rip),%zmm2        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e7f:	dec    %r8d
 3c95e82:	shr    $1,%al
 3c95e84:	mov    (%rdx),%rsi
 3c95e87:	lea    (%r8,%r8,2),%rdi
 3c95e8b:	mov    (%rdx,%rdi,8),%rdx
 3c95e8f:	vpermq %zmm0,%zmm2,%zmm0
 3c95e95:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e9c:	kmovd  %k0,%ecx
 3c95ea0:	and    %al,%cl
 3c95ea2:	cmpq   $0xffffffffffffffff,(%r9)
 3c95ea6:	jne    3c95eab <foreign_debug_check_mixed_batch+0x31b>
 3c95ea8:	mov    %rsi,(%r9)
 3c95eab:	movzbl %bpl,%edi
 3c95eaf:	xor    %r10d,%r10d
 3c95eb2:	bt     %r8d,%edi
 3c95eb6:	mov    $0xffffffffffffffff,%r8
 3c95ebd:	setb   %r10b
 3c95ec1:	lea    0x4(%rdx,%r10,4),%rdx
 3c95ec6:	mov    0x8(%r9),%r10
 3c95eca:	cmp    %r10,%rsi
 3c95ecd:	cmovb  %r8,%rdx
 3c95ed1:	cmp    %cl,%al
 3c95ed3:	cmovne %r8,%rdx
 3c95ed7:	cmp    $0xffffffffffffffff,%r10
 3c95edb:	cmove  %r10,%rdx
 3c95edf:	mov    %rdx,0x8(%r9)
 3c95ee3:	jmp    3c95e54 <foreign_debug_check_mixed_batch+0x2c4>
 3c95ee8:	mov    0x20(%rsi),%r14
 3c95eec:	cmp    $0xff,%r11b
 3c95ef0:	je     3c95efc <foreign_debug_check_mixed_batch+0x36c>
 3c95ef2:	test   $0x1,%r11b
 3c95ef6:	jne    3c95f68 <foreign_debug_check_mixed_batch+0x3d8>
 3c95ef8:	xor    %ebp,%ebp
 3c95efa:	jmp    3c95f70 <foreign_debug_check_mixed_batch+0x3e0>
 3c95efc:	mov    $0x410,%bp
 3c95f00:	vmovdqa -0x384e308(%rip),%ymm7        # 447c00 <foreign_order_sort.masks8+0x12e8>
 3c95f08:	vmovdqa -0x384e330(%rip),%ymm3        # 447be0 <foreign_order_sort.masks8+0x12c8>
 3c95f10:	kmovd  %ebp,%k5
 3c95f14:	mov    $0x4104,%bp
 3c95f18:	vmovdqu32 0x8c(%rdx),%zmm4{%k5}{z}
 3c95f22:	kmovd  %ebp,%k5
 3c95f26:	mov    $0x1041,%bp
 3c95f2a:	vmovdqu32 0x4c(%rdx),%zmm5{%k5}{z}
 3c95f34:	kmovd  %ebp,%k5
 3c95f38:	vmovdqu32 0xc(%rdx),%zmm6{%k5}{z}
 3c95f42:	kxnorb %k0,%k0,%k5
 3c95f46:	vpermi2d %zmm5,%zmm6,%zmm7
 3c95f4c:	vpermt2d %zmm4,%zmm3,%zmm7
 3c95f52:	vpxor  %xmm3,%xmm3,%xmm3
 3c95f56:	vpmovzxdq %ymm7,%zmm4
 3c95f5c:	vpgatherqq (%r14,%zmm4,8),%zmm3{%k5}
 3c95f63:	jmp    3c96081 <foreign_debug_check_mixed_batch+0x4f1>
 3c95f68:	mov    0xc(%rdx),%r15d
 3c95f6c:	mov    (%r14,%r15,8),%rbp
 3c95f70:	test   $0x2,%r11b
 3c95f74:	jne    3c95f81 <foreign_debug_check_mixed_batch+0x3f1>
 3c95f76:	movq   $0x0,0x18(%rsp)
 3c95f7f:	jmp    3c95f8e <foreign_debug_check_mixed_batch+0x3fe>
 3c95f81:	mov    0x24(%rdx),%r15d
 3c95f85:	mov    (%r14,%r15,8),%r15
 3c95f89:	mov    %r15,0x18(%rsp)
 3c95f8e:	test   $0x4,%r11b
 3c95f92:	jne    3c95f9f <foreign_debug_check_mixed_batch+0x40f>
 3c95f94:	movq   $0x0,0x10(%rsp)
 3c95f9d:	jmp    3c95fac <foreign_debug_check_mixed_batch+0x41c>
 3c95f9f:	mov    0x3c(%rdx),%r15d
 3c95fa3:	mov    (%r14,%r15,8),%r15
 3c95fa7:	mov    %r15,0x10(%rsp)
 3c95fac:	test   $0x8,%r11b
 3c95fb0:	jne    3c95fb7 <foreign_debug_check_mixed_batch+0x427>
 3c95fb2:	xor    %r15d,%r15d
 3c95fb5:	jmp    3c95fbf <foreign_debug_check_mixed_batch+0x42f>
 3c95fb7:	mov    0x54(%rdx),%r15d
 3c95fbb:	mov    (%r14,%r15,8),%r15
 3c95fbf:	test   $0x10,%r11b
 3c95fc3:	jne    3c95fd0 <foreign_debug_check_mixed_batch+0x440>
 3c95fc5:	movq   $0x0,0x8(%rsp)
 3c95fce:	jmp    3c95fe3 <foreign_debug_check_mixed_batch+0x453>
 3c95fd0:	mov    %r15,%r12
 3c95fd3:	mov    0x6c(%rdx),%r15d
 3c95fd7:	mov    (%r14,%r15,8),%r15
 3c95fdb:	mov    %r15,0x8(%rsp)
 3c95fe0:	mov    %r12,%r15
 3c95fe3:	test   $0x20,%r11b
 3c95fe7:	jne    3c95fee <foreign_debug_check_mixed_batch+0x45e>
 3c95fe9:	xor    %r12d,%r12d
 3c95fec:	jmp    3c95ff9 <foreign_debug_check_mixed_batch+0x469>
 3c95fee:	mov    0x84(%rdx),%r12d
 3c95ff5:	mov    (%r14,%r12,8),%r12
 3c95ff9:	test   $0x40,%r11b
 3c95ffd:	jne    3c96004 <foreign_debug_check_mixed_batch+0x474>
 3c95fff:	xor    %r13d,%r13d
 3c96002:	jmp    3c9600f <foreign_debug_check_mixed_batch+0x47f>
 3c96004:	mov    0x9c(%rdx),%r13d
 3c9600b:	mov    (%r14,%r13,8),%r13
 3c9600f:	test   %r11b,%r11b
 3c96012:	js     3c96019 <foreign_debug_check_mixed_batch+0x489>
 3c96014:	xor    %r14d,%r14d
 3c96017:	jmp    3c96033 <foreign_debug_check_mixed_batch+0x4a3>
 3c96019:	mov    %r15,0x20(%rsp)
 3c9601e:	mov    %rbp,%r15
 3c96021:	mov    0xb4(%rdx),%ebp
 3c96027:	mov    (%r14,%rbp,8),%r14
 3c9602b:	mov    %r15,%rbp
 3c9602e:	mov    0x20(%rsp),%r15
 3c96033:	vmovq  0x8(%rsp),%xmm5
 3c96039:	vmovq  %r14,%xmm3
 3c9603e:	vmovq  %r13,%xmm4
 3c96043:	vmovq  %rbp,%xmm6
 3c96048:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c9604c:	vmovq  %r12,%xmm4
 3c96051:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c96055:	vmovq  0x10(%rsp),%xmm5
 3c9605b:	vinserti128 $0x1,%xmm3,%ymm4,%ymm3
 3c96061:	vmovq  %r15,%xmm4
 3c96066:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c9606a:	vmovq  0x18(%rsp),%xmm5
 3c96070:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c96074:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c9607a:	vinserti64x4 $0x1,%ymm3,%zmm4,%zmm3
 3c96081:	mov    $0x1,%r14b
 3c96084:	jmp    3c95ce2 <foreign_debug_check_mixed_batch+0x152>
 3c96089:	movzbl %dil,%esi
 3c9608d:	mov    %r9,%rdi
 3c96090:	add    $0x58,%rsp
 3c96094:	pop    %rbx
 3c96095:	pop    %r12
 3c96097:	pop    %r13
 3c96099:	pop    %r14
 3c9609b:	pop    %r15
 3c9609d:	pop    %rbp
 3c9609e:	jmp    3c960a3 <foreign_debug_checked_fields>
