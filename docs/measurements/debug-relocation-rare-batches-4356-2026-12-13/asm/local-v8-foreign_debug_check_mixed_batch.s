0000000003c95bc0 <foreign_debug_check_mixed_batch>:
 3c95bc0:	push   %rbp
 3c95bc1:	push   %r15
 3c95bc3:	push   %r14
 3c95bc5:	push   %r13
 3c95bc7:	push   %r12
 3c95bc9:	push   %rbx
 3c95bca:	sub    $0x1e8,%rsp
 3c95bd1:	vmovdqa64 %zmm1,%zmm7
 3c95bd7:	vpandq -0x384f529(%rip){1to8},%zmm1,%zmm1        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95be1:	vpbroadcastq -0x384f593(%rip),%zmm3        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95beb:	mov    $0xff,%eax
 3c95bf0:	vpbroadcastq -0x384f57a(%rip),%zmm9        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bfa:	vmovdqa64 %zmm0,%zmm6
 3c95c00:	vpsrlq $0x20,%zmm7,%zmm0
 3c95c07:	vpxor  %xmm5,%xmm5,%xmm5
 3c95c0b:	bzhi   %edx,%eax,%ebp
 3c95c10:	kmovd  %ebp,%k4
 3c95c14:	vptestmq %zmm0,%zmm0,%k5{%k4}
 3c95c1a:	vpsllvq %zmm1,%zmm3,%zmm8
 3c95c20:	kmovd  %k5,%r14d
 3c95c24:	vptestmq -0x384f5ce(%rip){1to8},%zmm8,%k0{%k4}        # 446660 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c2e:	vptestmq -0x384f5d0(%rip){1to8},%zmm8,%k3{%k4}        # 446668 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c38:	kmovd  %k0,%eax
 3c95c3c:	vptestmq -0x384f5d6(%rip){1to8},%zmm8,%k0{%k4}        # 446670 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c46:	vpbroadcastq -0x384f5c8(%rip),%zmm9{%k3}        # 446688 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c50:	kmovd  %k0,%r15d
 3c95c54:	cmp    %bpl,%al
 3c95c57:	jne    3c95ce1 <foreign_debug_check_mixed_batch+0x121>
 3c95c5d:	vpbroadcastq 0x10(%rdi),%zmm1
 3c95c64:	vpsubq %zmm6,%zmm1,%zmm3
 3c95c6a:	vpcmpnltuq %zmm6,%zmm1,%k1
 3c95c71:	vpcmpleuq %zmm3,%zmm9,%k0{%k1}
 3c95c78:	kandb  %k4,%k0,%k0
 3c95c7c:	kmovd  %k0,%eax
 3c95c80:	cmp    %bpl,%al
 3c95c83:	jne    3c95ce1 <foreign_debug_check_mixed_batch+0x121>
 3c95c85:	mov    (%rdi),%rax
 3c95c88:	mov    0x80(%rax),%eax
 3c95c8e:	vpbroadcastq %rax,%zmm1
 3c95c94:	vpcmpgtq %zmm0,%zmm1,%k0{%k4}
 3c95c9a:	kmovd  %k0,%eax
 3c95c9e:	cmp    %bpl,%al
 3c95ca1:	sete   %al
 3c95ca4:	jne    3c95ce3 <foreign_debug_check_mixed_batch+0x123>
 3c95ca6:	test   %r14b,%r14b
 3c95ca9:	je     3c95ce3 <foreign_debug_check_mixed_batch+0x123>
 3c95cab:	cmp    $0xff,%r14b
 3c95caf:	jne    3c95ecd <foreign_debug_check_mixed_batch+0x30d>
 3c95cb5:	vpbroadcastq %xmm0,%zmm1
 3c95cbb:	vpcmpneqq %zmm1,%zmm0,%k0
 3c95cc2:	kmovd  %k0,%eax
 3c95cc6:	test   %al,%al
 3c95cc8:	jne    3c95ecd <foreign_debug_check_mixed_batch+0x30d>
 3c95cce:	mov    0xc(%rsi),%eax
 3c95cd1:	mov    0x20(%rdi),%r8
 3c95cd5:	vpbroadcastq (%r8,%rax,8),%zmm5
 3c95cdc:	jmp    3c96076 <foreign_debug_check_mixed_batch+0x4b6>
 3c95ce1:	xor    %eax,%eax
 3c95ce3:	mov    %r14d,%r8d
 3c95ce6:	vpsrlq $0x3d,%zmm5,%zmm10
 3c95ced:	and    %bpl,%r8b
 3c95cf0:	kmovd  %r8d,%k6
 3c95cf5:	test   %al,%al
 3c95cf7:	je     3c95da1 <foreign_debug_check_mixed_batch+0x1e1>
 3c95cfd:	vpcmpeqq -0x384f66f(%rip){1to8},%zmm10,%k1{%k6}        # 446698 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d07:	kmovd  %k1,%r12d
 3c95d0b:	test   %r12b,%r12b
 3c95d0e:	je     3c95da1 <foreign_debug_check_mixed_batch+0x1e1>
 3c95d14:	vpsrlq $0x20,%zmm5,%zmm0
 3c95d1b:	vpandq -0x384f67d(%rip){1to8},%zmm0,%zmm0        # 4466a8 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d25:	vpandq -0x384f677(%rip){1to8},%zmm5,%zmm4        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d2f:	movzbl %r12b,%eax
 3c95d33:	vptestmq -0x384f69d(%rip){1to8},%zmm5,%k2{%k1}        # 4466a0 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d3d:	mov    0x30(%rdi),%r8
 3c95d41:	tzcnt  %eax,%eax
 3c95d45:	vpbroadcastq %rax,%zmm3
 3c95d4b:	vpermq %zmm0,%zmm3,%zmm3
 3c95d51:	vpaddq %zmm2,%zmm4,%zmm1
 3c95d57:	vmovq  %xmm3,%rax
 3c95d5c:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c95d62:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d68:	lea    (%rax,%rax,4),%rax
 3c95d6c:	shl    $0x4,%rax
 3c95d70:	vpcmpleuq 0x10(%r8,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d79:	kmovd  %k0,%r13d
 3c95d7d:	knotb  %k1,%k0
 3c95d81:	kmovd  %k0,%eax
 3c95d85:	and    %r12b,%al
 3c95d88:	jne    3c9607d <foreign_debug_check_mixed_batch+0x4bd>
 3c95d8e:	cmp    %r12b,%r13b
 3c95d91:	jne    3c95e22 <foreign_debug_check_mixed_batch+0x262>
 3c95d97:	and    %r15b,%r12b
 3c95d9a:	je     3c95da5 <foreign_debug_check_mixed_batch+0x1e5>
 3c95d9c:	jmp    3c95e22 <foreign_debug_check_mixed_batch+0x262>
 3c95da1:	test   %al,%al
 3c95da3:	je     3c95e22 <foreign_debug_check_mixed_batch+0x262>
 3c95da5:	vpcmpeqq -0x384f757(%rip){1to8},%zmm10,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95daf:	vpcmpeqq -0x384f739(%rip){1to8},%zmm10,%k0{%k5}        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95db9:	kmovd  %k1,%r8d
 3c95dbd:	kmovd  %k0,%eax
 3c95dc1:	and    %r8b,%r15b
 3c95dc4:	or     %al,%r15b
 3c95dc7:	jne    3c95e22 <foreign_debug_check_mixed_batch+0x262>
 3c95dc9:	vpandq -0x384f743(%rip){1to8},%zmm5,%zmm0        # 446690 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95dd3:	vptestmq -0x384f765(%rip){1to8},%zmm8,%k2{%k4}        # 446678 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95ddd:	not    %r14b
 3c95de0:	kmovd  %k3,%eax
 3c95de4:	kmovd  %r14d,%k3
 3c95de9:	or     %r8b,%r14b
 3c95dec:	mov    %eax,%r8d
 3c95def:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c95df5:	not    %r8b
 3c95df8:	and    %bpl,%r14b
 3c95dfb:	and    %r8b,%r14b
 3c95dfe:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c95e04:	vpaddq -0x384f75e(%rip){1to8},%zmm1,%zmm1{%k2}        # 4466b0 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e0e:	vpcmpnleuq -0x384f761(%rip){1to8},%zmm1,%k0        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e19:	kmovd  %k0,%r8d
 3c95e1d:	test   %r14b,%r8b
 3c95e20:	je     3c95e50 <foreign_debug_check_mixed_batch+0x290>
 3c95e22:	vpsllq $0x3f,%zmm8,%zmm0
 3c95e29:	vpmovq2m %zmm0,%k0
 3c95e2f:	ktestb %k4,%k0
 3c95e33:	jne    3c95ee9 <foreign_debug_check_mixed_batch+0x329>
 3c95e39:	xor    %eax,%eax
 3c95e3b:	add    $0x1e8,%rsp
 3c95e42:	pop    %rbx
 3c95e43:	pop    %r12
 3c95e45:	pop    %r13
 3c95e47:	pop    %r14
 3c95e49:	pop    %r15
 3c95e4b:	pop    %rbp
 3c95e4c:	vzeroupper
 3c95e4f:	ret
 3c95e50:	vmovdqa64 -0x385795a(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e5a:	dec    %edx
 3c95e5c:	vpaddq %zmm6,%zmm9,%zmm1
 3c95e62:	shr    $1,%ebp
 3c95e64:	mov    (%rsi),%r8
 3c95e67:	lea    (%rdx,%rdx,2),%r9
 3c95e6b:	mov    (%rsi,%r9,8),%rsi
 3c95e6f:	vpermq %zmm6,%zmm0,%zmm0
 3c95e75:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e7c:	kmovd  %k0,%edi
 3c95e80:	and    %bpl,%dil
 3c95e83:	cmpq   $0xffffffffffffffff,(%rcx)
 3c95e87:	jne    3c95e8c <foreign_debug_check_mixed_batch+0x2cc>
 3c95e89:	mov    %r8,(%rcx)
 3c95e8c:	movzbl %al,%eax
 3c95e8f:	xor    %r9d,%r9d
 3c95e92:	bt     %edx,%eax
 3c95e95:	setb   %r9b
 3c95e99:	lea    0x4(%rsi,%r9,4),%rax
 3c95e9e:	mov    0x8(%rcx),%r9
 3c95ea2:	movzbl %dil,%esi
 3c95ea6:	mov    $0xffffffffffffffff,%rdi
 3c95ead:	cmp    %r9,%r8
 3c95eb0:	cmovb  %rdi,%rax
 3c95eb4:	cmp    %esi,%ebp
 3c95eb6:	cmovne %rdi,%rax
 3c95eba:	cmp    $0xffffffffffffffff,%r9
 3c95ebe:	cmove  %r9,%rax
 3c95ec2:	mov    %rax,0x8(%rcx)
 3c95ec6:	mov    $0x1,%al
 3c95ec8:	jmp    3c95e3b <foreign_debug_check_mixed_batch+0x27b>
 3c95ecd:	mov    0x20(%rdi),%rax
 3c95ed1:	cmp    $0xff,%r14b
 3c95ed5:	je     3c95f0b <foreign_debug_check_mixed_batch+0x34b>
 3c95ed7:	test   $0x1,%r14b
 3c95edb:	jne    3c95f7d <foreign_debug_check_mixed_batch+0x3bd>
 3c95ee1:	xor    %r8d,%r8d
 3c95ee4:	jmp    3c95f85 <foreign_debug_check_mixed_batch+0x3c5>
 3c95ee9:	vmovdqa64 %zmm6,%zmm0
 3c95eef:	vmovdqa64 %zmm7,%zmm1
 3c95ef5:	add    $0x1e8,%rsp
 3c95efc:	pop    %rbx
 3c95efd:	pop    %r12
 3c95eff:	pop    %r13
 3c95f01:	pop    %r14
 3c95f03:	pop    %r15
 3c95f05:	pop    %rbp
 3c95f06:	jmp    3c961e5 <foreign_debug_check_skipping_batch>
 3c95f0b:	mov    $0x410,%r8w
 3c95f10:	vmovdqa -0x384e238(%rip),%ymm4        # 447ce0 <foreign_order_sort.masks8+0x1300>
 3c95f18:	vmovdqa -0x384e260(%rip),%ymm0        # 447cc0 <foreign_order_sort.masks8+0x12e0>
 3c95f20:	kmovd  %r8d,%k1
 3c95f25:	mov    $0x4104,%r8w
 3c95f2a:	vmovdqu32 0x8c(%rsi),%zmm1{%k1}{z}
 3c95f34:	kmovd  %r8d,%k1
 3c95f39:	mov    $0x1041,%r8w
 3c95f3e:	vmovdqu32 0x4c(%rsi),%zmm5{%k1}{z}
 3c95f48:	kmovd  %r8d,%k1
 3c95f4d:	vmovdqu32 0xc(%rsi),%zmm3{%k1}{z}
 3c95f57:	kxnorb %k0,%k0,%k1
 3c95f5b:	vpermi2d %zmm5,%zmm3,%zmm4
 3c95f61:	vpxor  %xmm5,%xmm5,%xmm5
 3c95f65:	vpermt2d %zmm1,%zmm0,%zmm4
 3c95f6b:	vpmovzxdq %ymm4,%zmm0
 3c95f71:	vpgatherqq (%rax,%zmm0,8),%zmm5{%k1}
 3c95f78:	jmp    3c96076 <foreign_debug_check_mixed_batch+0x4b6>
 3c95f7d:	mov    0xc(%rsi),%r8d
 3c95f81:	mov    (%rax,%r8,8),%r8
 3c95f85:	test   $0x2,%r14b
 3c95f89:	jne    3c95f90 <foreign_debug_check_mixed_batch+0x3d0>
 3c95f8b:	xor    %r9d,%r9d
 3c95f8e:	jmp    3c95f98 <foreign_debug_check_mixed_batch+0x3d8>
 3c95f90:	mov    0x24(%rsi),%r9d
 3c95f94:	mov    (%rax,%r9,8),%r9
 3c95f98:	test   $0x4,%r14b
 3c95f9c:	jne    3c95fa3 <foreign_debug_check_mixed_batch+0x3e3>
 3c95f9e:	xor    %r10d,%r10d
 3c95fa1:	jmp    3c95fab <foreign_debug_check_mixed_batch+0x3eb>
 3c95fa3:	mov    0x3c(%rsi),%r10d
 3c95fa7:	mov    (%rax,%r10,8),%r10
 3c95fab:	test   $0x8,%r14b
 3c95faf:	jne    3c95fb6 <foreign_debug_check_mixed_batch+0x3f6>
 3c95fb1:	xor    %r11d,%r11d
 3c95fb4:	jmp    3c95fbe <foreign_debug_check_mixed_batch+0x3fe>
 3c95fb6:	mov    0x54(%rsi),%r11d
 3c95fba:	mov    (%rax,%r11,8),%r11
 3c95fbe:	test   $0x10,%r14b
 3c95fc2:	jne    3c95fc8 <foreign_debug_check_mixed_batch+0x408>
 3c95fc4:	xor    %ebx,%ebx
 3c95fc6:	jmp    3c95fcf <foreign_debug_check_mixed_batch+0x40f>
 3c95fc8:	mov    0x6c(%rsi),%ebx
 3c95fcb:	mov    (%rax,%rbx,8),%rbx
 3c95fcf:	test   $0x20,%r14b
 3c95fd3:	jne    3c95fda <foreign_debug_check_mixed_batch+0x41a>
 3c95fd5:	xor    %r12d,%r12d
 3c95fd8:	jmp    3c95fe5 <foreign_debug_check_mixed_batch+0x425>
 3c95fda:	mov    0x84(%rsi),%r12d
 3c95fe1:	mov    (%rax,%r12,8),%r12
 3c95fe5:	test   $0x40,%r14b
 3c95fe9:	jne    3c95ff0 <foreign_debug_check_mixed_batch+0x430>
 3c95feb:	xor    %r13d,%r13d
 3c95fee:	jmp    3c95ffb <foreign_debug_check_mixed_batch+0x43b>
 3c95ff0:	mov    0x9c(%rsi),%r13d
 3c95ff7:	mov    (%rax,%r13,8),%r13
 3c95ffb:	test   %r14b,%r14b
 3c95ffe:	js     3c96004 <foreign_debug_check_mixed_batch+0x444>
 3c96000:	xor    %eax,%eax
 3c96002:	jmp    3c9602b <foreign_debug_check_mixed_batch+0x46b>
 3c96004:	mov    %r11,0x8(%rsp)
 3c96009:	mov    %r10,%r11
 3c9600c:	mov    %r9,%r10
 3c9600f:	mov    %r8,%r9
 3c96012:	mov    0xb4(%rsi),%r8d
 3c96019:	mov    (%rax,%r8,8),%rax
 3c9601d:	mov    %r9,%r8
 3c96020:	mov    %r10,%r9
 3c96023:	mov    %r11,%r10
 3c96026:	mov    0x8(%rsp),%r11
 3c9602b:	vmovq  %rax,%xmm0
 3c96030:	vmovq  %r13,%xmm1
 3c96035:	vmovq  %rbx,%xmm3
 3c9603a:	vmovq  %r9,%xmm4
 3c9603f:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c96043:	vmovq  %r12,%xmm1
 3c96048:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c9604c:	vmovq  %r10,%xmm3
 3c96051:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c96057:	vmovq  %r11,%xmm1
 3c9605c:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96060:	vmovq  %r8,%xmm3
 3c96065:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c96069:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c9606f:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm5
 3c96076:	mov    $0x1,%al
 3c96078:	jmp    3c95ce3 <foreign_debug_check_mixed_batch+0x123>
 3c9607d:	movzbl %al,%eax
 3c96080:	mov    %rsi,0x8(%rsp)
 3c96085:	mov    %rcx,0x18(%rsp)
 3c9608a:	mov    %rdx,0x10(%rsp)
 3c9608f:	vmovdqu64 %zmm2,0x1a0(%rsp)
 3c9609a:	vmovdqu64 %zmm6,0x160(%rsp)
 3c960a5:	vmovdqu64 %zmm7,0x120(%rsp)
 3c960b0:	vmovdqu64 %zmm8,0xe0(%rsp)
 3c960bb:	kmovw  %k4,0x6(%rsp)
 3c960c1:	vmovdqu64 %zmm9,0xa0(%rsp)
 3c960cc:	kmovw  %k3,0x4(%rsp)
 3c960d2:	kmovw  %k5,0x2(%rsp)
 3c960d8:	vmovdqu64 %zmm5,0x60(%rsp)
 3c960e3:	vmovdqu64 %zmm10,0x20(%rsp)
 3c960ee:	mov    %rdi,%rbx
 3c960f1:	kmovw  %k6,(%rsp)
 3c960f6:	mov    %eax,%esi
 3c960f8:	call   3c96187 <foreign_debug_strings_further>
 3c960fd:	vmovdqu64 0x20(%rsp),%zmm10
 3c96108:	vmovdqu64 0x60(%rsp),%zmm5
 3c96113:	vmovdqu64 0xa0(%rsp),%zmm9
 3c9611e:	vmovdqu64 0xe0(%rsp),%zmm8
 3c96129:	vmovdqu64 0x120(%rsp),%zmm7
 3c96134:	vmovdqu64 0x160(%rsp),%zmm6
 3c9613f:	vmovdqu64 0x1a0(%rsp),%zmm2
 3c9614a:	kmovw  (%rsp),%k6
 3c9614f:	kmovw  0x2(%rsp),%k5
 3c96155:	kmovw  0x4(%rsp),%k3
 3c9615b:	kmovw  0x6(%rsp),%k4
 3c96161:	mov    0x8(%rsp),%rsi
 3c96166:	mov    0x10(%rsp),%rdx
 3c9616b:	mov    0x18(%rsp),%rcx
 3c96170:	or     %r13b,%al
 3c96173:	mov    %rbx,%rdi
 3c96176:	mov    %eax,%r13d
 3c96179:	cmp    %r12b,%r13b
 3c9617c:	je     3c95d97 <foreign_debug_check_mixed_batch+0x1d7>
 3c96182:	jmp    3c95e22 <foreign_debug_check_mixed_batch+0x262>
