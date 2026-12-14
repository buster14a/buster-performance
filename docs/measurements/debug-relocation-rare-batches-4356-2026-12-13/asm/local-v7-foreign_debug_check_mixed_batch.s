0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x228,%rsp
 3c95ba1:	vmovdqa64 %zmm1,%zmm7
 3c95ba7:	vpandq -0x384f4f9(%rip){1to8},%zmm1,%zmm1        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95bb1:	vpbroadcastq -0x384f563(%rip),%zmm3        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bbb:	mov    $0xff,%eax
 3c95bc0:	vpbroadcastq -0x384f54a(%rip),%zmm9        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bca:	vmovdqa64 %zmm0,%zmm6
 3c95bd0:	vpxor  %xmm0,%xmm0,%xmm0
 3c95bd4:	vmovdqu %ymm0,0x10(%rdi)
 3c95bd9:	vmovdqu %ymm0,(%rdi)
 3c95bdd:	vpsrlq $0x20,%zmm7,%zmm0
 3c95be4:	mov    %rdi,%rbx
 3c95be7:	vpxor  %xmm5,%xmm5,%xmm5
 3c95beb:	bzhi   %r8d,%eax,%ebp
 3c95bf0:	kmovd  %ebp,%k4
 3c95bf4:	vptestmq %zmm0,%zmm0,%k5{%k4}
 3c95bfa:	vpsllvq %zmm1,%zmm3,%zmm8
 3c95c00:	kmovd  %k5,%r14d
 3c95c04:	vptestmq -0x384f5ae(%rip){1to8},%zmm8,%k0{%k4}        # 446660 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c0e:	vptestmq -0x384f5b0(%rip){1to8},%zmm8,%k3{%k4}        # 446668 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c18:	kmovd  %k0,%eax
 3c95c1c:	vptestmq -0x384f5b6(%rip){1to8},%zmm8,%k0{%k4}        # 446670 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c26:	vpbroadcastq -0x384f5a8(%rip),%zmm9{%k3}        # 446688 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c30:	kmovd  %k0,%r15d
 3c95c34:	cmp    %bpl,%al
 3c95c37:	jne    3c95cc1 <foreign_debug_check_mixed_batch+0x131>
 3c95c3d:	vpbroadcastq 0x10(%rsi),%zmm1
 3c95c44:	vpsubq %zmm6,%zmm1,%zmm3
 3c95c4a:	vpcmpnltuq %zmm6,%zmm1,%k1
 3c95c51:	vpcmpleuq %zmm3,%zmm9,%k0{%k1}
 3c95c58:	kandb  %k4,%k0,%k0
 3c95c5c:	kmovd  %k0,%eax
 3c95c60:	cmp    %bpl,%al
 3c95c63:	jne    3c95cc1 <foreign_debug_check_mixed_batch+0x131>
 3c95c65:	mov    (%rsi),%rax
 3c95c68:	mov    0x80(%rax),%eax
 3c95c6e:	vpbroadcastq %rax,%zmm1
 3c95c74:	vpcmpgtq %zmm0,%zmm1,%k0{%k4}
 3c95c7a:	kmovd  %k0,%eax
 3c95c7e:	cmp    %bpl,%al
 3c95c81:	sete   %al
 3c95c84:	jne    3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c95c86:	test   %r14b,%r14b
 3c95c89:	je     3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c95c8b:	cmp    $0xff,%r14b
 3c95c8f:	jne    3c95ed8 <foreign_debug_check_mixed_batch+0x348>
 3c95c95:	vpbroadcastq %xmm0,%zmm1
 3c95c9b:	vpcmpneqq %zmm1,%zmm0,%k0
 3c95ca2:	kmovd  %k0,%eax
 3c95ca6:	test   %al,%al
 3c95ca8:	jne    3c95ed8 <foreign_debug_check_mixed_batch+0x348>
 3c95cae:	mov    0xc(%rdx),%eax
 3c95cb1:	mov    0x20(%rsi),%rdi
 3c95cb5:	vpbroadcastq (%rdi,%rax,8),%zmm5
 3c95cbc:	jmp    3c96081 <foreign_debug_check_mixed_batch+0x4f1>
 3c95cc1:	xor    %eax,%eax
 3c95cc3:	mov    %r14d,%edi
 3c95cc6:	vpsrlq $0x3d,%zmm5,%zmm10
 3c95ccd:	and    %bpl,%dil
 3c95cd0:	kmovd  %edi,%k6
 3c95cd4:	test   %al,%al
 3c95cd6:	je     3c95d80 <foreign_debug_check_mixed_batch+0x1f0>
 3c95cdc:	vpcmpeqq -0x384f64e(%rip){1to8},%zmm10,%k1{%k6}        # 446698 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95ce6:	kmovd  %k1,%r12d
 3c95cea:	test   %r12b,%r12b
 3c95ced:	je     3c95d80 <foreign_debug_check_mixed_batch+0x1f0>
 3c95cf3:	vpsrlq $0x20,%zmm5,%zmm0
 3c95cfa:	vpandq -0x384f65c(%rip){1to8},%zmm0,%zmm0        # 4466a8 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d04:	vpandq -0x384f656(%rip){1to8},%zmm5,%zmm4        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d0e:	movzbl %r12b,%eax
 3c95d12:	vptestmq -0x384f67c(%rip){1to8},%zmm5,%k2{%k1}        # 4466a0 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d1c:	mov    0x30(%rsi),%rdi
 3c95d20:	tzcnt  %eax,%eax
 3c95d24:	vpbroadcastq %rax,%zmm3
 3c95d2a:	vpermq %zmm0,%zmm3,%zmm3
 3c95d30:	vpaddq %zmm2,%zmm4,%zmm1
 3c95d36:	vmovq  %xmm3,%rax
 3c95d3b:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c95d41:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d47:	lea    (%rax,%rax,4),%rax
 3c95d4b:	shl    $0x4,%rax
 3c95d4f:	vpcmpleuq 0x10(%rdi,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d58:	kmovd  %k0,%r13d
 3c95d5c:	knotb  %k1,%k0
 3c95d60:	kmovd  %k0,%eax
 3c95d64:	and    %r12b,%al
 3c95d67:	jne    3c96088 <foreign_debug_check_mixed_batch+0x4f8>
 3c95d6d:	cmp    %r12b,%r13b
 3c95d70:	jne    3c95e00 <foreign_debug_check_mixed_batch+0x270>
 3c95d76:	and    %r15b,%r12b
 3c95d79:	je     3c95d84 <foreign_debug_check_mixed_batch+0x1f4>
 3c95d7b:	jmp    3c95e00 <foreign_debug_check_mixed_batch+0x270>
 3c95d80:	test   %al,%al
 3c95d82:	je     3c95e00 <foreign_debug_check_mixed_batch+0x270>
 3c95d84:	vpcmpeqq -0x384f736(%rip){1to8},%zmm10,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95d8e:	vpcmpeqq -0x384f718(%rip){1to8},%zmm10,%k0{%k5}        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95d98:	kmovd  %k1,%edi
 3c95d9c:	kmovd  %k0,%eax
 3c95da0:	and    %dil,%r15b
 3c95da3:	or     %al,%r15b
 3c95da6:	jne    3c95e00 <foreign_debug_check_mixed_batch+0x270>
 3c95da8:	vpandq -0x384f722(%rip){1to8},%zmm5,%zmm0        # 446690 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95db2:	vptestmq -0x384f744(%rip){1to8},%zmm8,%k2{%k4}        # 446678 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95dbc:	not    %r14b
 3c95dbf:	kmovd  %k3,%eax
 3c95dc3:	kmovd  %r14d,%k3
 3c95dc8:	or     %dil,%r14b
 3c95dcb:	mov    %eax,%edi
 3c95dcd:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c95dd3:	not    %dil
 3c95dd6:	and    %bpl,%r14b
 3c95dd9:	and    %dil,%r14b
 3c95ddc:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c95de2:	vpaddq -0x384f73c(%rip){1to8},%zmm1,%zmm1{%k2}        # 4466b0 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95dec:	vpcmpnleuq -0x384f73f(%rip){1to8},%zmm1,%k0        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95df7:	kmovd  %k0,%edi
 3c95dfb:	test   %r14b,%dil
 3c95dfe:	je     3c95e5d <foreign_debug_check_mixed_batch+0x2cd>
 3c95e00:	vpsllq $0x3f,%zmm8,%zmm0
 3c95e07:	vpmovq2m %zmm0,%k0
 3c95e0d:	ktestb %k4,%k0
 3c95e11:	jne    3c95ef4 <foreign_debug_check_mixed_batch+0x364>
 3c95e17:	mov    %r8d,%eax
 3c95e1a:	add    %rcx,%rax
 3c95e1d:	lea    0x30(%rsp),%rdi
 3c95e22:	mov    %rcx,%rdx
 3c95e25:	mov    %r9,%r8
 3c95e28:	mov    %rax,%rcx
 3c95e2b:	vzeroupper
 3c95e2e:	call   3c951e0 <foreign_debug_check>
 3c95e33:	vmovdqu 0x40(%rsp),%ymm1
 3c95e39:	vmovdqu 0x30(%rsp),%ymm0
 3c95e3f:	vmovdqu %ymm1,0x10(%rbx)
 3c95e44:	vmovdqu %ymm0,(%rbx)
 3c95e48:	add    $0x228,%rsp
 3c95e4f:	pop    %rbx
 3c95e50:	pop    %r12
 3c95e52:	pop    %r13
 3c95e54:	pop    %r14
 3c95e56:	pop    %r15
 3c95e58:	pop    %rbp
 3c95e59:	vzeroupper
 3c95e5c:	ret
 3c95e5d:	vmovdqa64 -0x3857967(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e67:	dec    %r8d
 3c95e6a:	vpaddq %zmm6,%zmm9,%zmm1
 3c95e70:	shr    $1,%ebp
 3c95e72:	mov    (%rdx),%rsi
 3c95e75:	lea    (%r8,%r8,2),%rdi
 3c95e79:	mov    (%rdx,%rdi,8),%rdx
 3c95e7d:	vpermq %zmm6,%zmm0,%zmm0
 3c95e83:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e8a:	kmovd  %k0,%ecx
 3c95e8e:	and    %bpl,%cl
 3c95e91:	cmpq   $0xffffffffffffffff,(%r9)
 3c95e95:	jne    3c95e9a <foreign_debug_check_mixed_batch+0x30a>
 3c95e97:	mov    %rsi,(%r9)
 3c95e9a:	movzbl %al,%eax
 3c95e9d:	xor    %edi,%edi
 3c95e9f:	movzbl %cl,%ecx
 3c95ea2:	bt     %r8d,%eax
 3c95ea6:	mov    0x8(%r9),%r8
 3c95eaa:	setb   %dil
 3c95eae:	lea    0x4(%rdx,%rdi,4),%rax
 3c95eb3:	mov    $0xffffffffffffffff,%rdi
 3c95eba:	cmp    %r8,%rsi
 3c95ebd:	cmovb  %rdi,%rax
 3c95ec1:	cmp    %ecx,%ebp
 3c95ec3:	cmovne %rdi,%rax
 3c95ec7:	cmp    $0xffffffffffffffff,%r8
 3c95ecb:	cmove  %r8,%rax
 3c95ecf:	mov    %rax,0x8(%r9)
 3c95ed3:	jmp    3c95e48 <foreign_debug_check_mixed_batch+0x2b8>
 3c95ed8:	mov    0x20(%rsi),%rax
 3c95edc:	cmp    $0xff,%r14b
 3c95ee0:	je     3c95f0f <foreign_debug_check_mixed_batch+0x37f>
 3c95ee2:	test   $0x1,%r14b
 3c95ee6:	jne    3c95f7b <foreign_debug_check_mixed_batch+0x3eb>
 3c95eec:	xor    %r11d,%r11d
 3c95eef:	jmp    3c95f82 <foreign_debug_check_mixed_batch+0x3f2>
 3c95ef4:	lea    0x30(%rsp),%rdi
 3c95ef9:	vmovdqa64 %zmm6,%zmm0
 3c95eff:	vmovdqa64 %zmm7,%zmm1
 3c95f05:	call   3c96201 <foreign_debug_check_skipping_batch>
 3c95f0a:	jmp    3c95e33 <foreign_debug_check_mixed_batch+0x2a3>
 3c95f0f:	mov    $0x410,%di
 3c95f13:	vmovdqa -0x384e23b(%rip),%ymm4        # 447ce0 <foreign_order_sort.masks8+0x1300>
 3c95f1b:	vmovdqa -0x384e263(%rip),%ymm0        # 447cc0 <foreign_order_sort.masks8+0x12e0>
 3c95f23:	kmovd  %edi,%k1
 3c95f27:	mov    $0x4104,%di
 3c95f2b:	vmovdqu32 0x8c(%rdx),%zmm1{%k1}{z}
 3c95f35:	kmovd  %edi,%k1
 3c95f39:	mov    $0x1041,%di
 3c95f3d:	vmovdqu32 0x4c(%rdx),%zmm5{%k1}{z}
 3c95f47:	kmovd  %edi,%k1
 3c95f4b:	vmovdqu32 0xc(%rdx),%zmm3{%k1}{z}
 3c95f55:	kxnorb %k0,%k0,%k1
 3c95f59:	vpermi2d %zmm5,%zmm3,%zmm4
 3c95f5f:	vpxor  %xmm5,%xmm5,%xmm5
 3c95f63:	vpermt2d %zmm1,%zmm0,%zmm4
 3c95f69:	vpmovzxdq %ymm4,%zmm0
 3c95f6f:	vpgatherqq (%rax,%zmm0,8),%zmm5{%k1}
 3c95f76:	jmp    3c96081 <foreign_debug_check_mixed_batch+0x4f1>
 3c95f7b:	mov    0xc(%rdx),%edi
 3c95f7e:	mov    (%rax,%rdi,8),%r11
 3c95f82:	test   $0x2,%r14b
 3c95f86:	jne    3c95f8d <foreign_debug_check_mixed_batch+0x3fd>
 3c95f88:	xor    %r12d,%r12d
 3c95f8b:	jmp    3c95f94 <foreign_debug_check_mixed_batch+0x404>
 3c95f8d:	mov    0x24(%rdx),%edi
 3c95f90:	mov    (%rax,%rdi,8),%r12
 3c95f94:	test   $0x4,%r14b
 3c95f98:	jne    3c95f9f <foreign_debug_check_mixed_batch+0x40f>
 3c95f9a:	xor    %r13d,%r13d
 3c95f9d:	jmp    3c95fa6 <foreign_debug_check_mixed_batch+0x416>
 3c95f9f:	mov    0x3c(%rdx),%edi
 3c95fa2:	mov    (%rax,%rdi,8),%r13
 3c95fa6:	test   $0x8,%r14b
 3c95faa:	jne    3c95fb7 <foreign_debug_check_mixed_batch+0x427>
 3c95fac:	movq   $0x0,0x10(%rsp)
 3c95fb5:	jmp    3c95fc3 <foreign_debug_check_mixed_batch+0x433>
 3c95fb7:	mov    0x54(%rdx),%edi
 3c95fba:	mov    (%rax,%rdi,8),%rdi
 3c95fbe:	mov    %rdi,0x10(%rsp)
 3c95fc3:	test   $0x10,%r14b
 3c95fc7:	jne    3c95fd4 <foreign_debug_check_mixed_batch+0x444>
 3c95fc9:	movq   $0x0,0x8(%rsp)
 3c95fd2:	jmp    3c95fe0 <foreign_debug_check_mixed_batch+0x450>
 3c95fd4:	mov    0x6c(%rdx),%edi
 3c95fd7:	mov    (%rax,%rdi,8),%rdi
 3c95fdb:	mov    %rdi,0x8(%rsp)
 3c95fe0:	test   $0x20,%r14b
 3c95fe4:	jne    3c95fea <foreign_debug_check_mixed_batch+0x45a>
 3c95fe6:	xor    %edi,%edi
 3c95fe8:	jmp    3c95ff4 <foreign_debug_check_mixed_batch+0x464>
 3c95fea:	mov    0x84(%rdx),%edi
 3c95ff0:	mov    (%rax,%rdi,8),%rdi
 3c95ff4:	test   $0x40,%r14b
 3c95ff8:	jne    3c95fff <foreign_debug_check_mixed_batch+0x46f>
 3c95ffa:	xor    %r10d,%r10d
 3c95ffd:	jmp    3c9600a <foreign_debug_check_mixed_batch+0x47a>
 3c95fff:	mov    0x9c(%rdx),%r10d
 3c96006:	mov    (%rax,%r10,8),%r10
 3c9600a:	test   %r14b,%r14b
 3c9600d:	js     3c96013 <foreign_debug_check_mixed_batch+0x483>
 3c9600f:	xor    %eax,%eax
 3c96011:	jmp    3c96034 <foreign_debug_check_mixed_batch+0x4a4>
 3c96013:	mov    %r13,0x18(%rsp)
 3c96018:	mov    %r12,%r13
 3c9601b:	mov    %r11,%r12
 3c9601e:	mov    0xb4(%rdx),%r11d
 3c96025:	mov    (%rax,%r11,8),%rax
 3c96029:	mov    %r12,%r11
 3c9602c:	mov    %r13,%r12
 3c9602f:	mov    0x18(%rsp),%r13
 3c96034:	vmovq  0x8(%rsp),%xmm3
 3c9603a:	vmovq  %rax,%xmm0
 3c9603f:	vmovq  %r10,%xmm1
 3c96044:	vmovq  %r12,%xmm4
 3c96049:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c9604d:	vmovq  %rdi,%xmm1
 3c96052:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96056:	vmovq  %r13,%xmm3
 3c9605b:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c96061:	vmovq  0x10(%rsp),%xmm1
 3c96067:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c9606b:	vmovq  %r11,%xmm3
 3c96070:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c96074:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c9607a:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm5
 3c96081:	mov    $0x1,%al
 3c96083:	jmp    3c95cc3 <foreign_debug_check_mixed_batch+0x133>
 3c96088:	movzbl %al,%eax
 3c9608b:	mov    %rsi,%rdi
 3c9608e:	mov    %rsi,0x10(%rsp)
 3c96093:	mov    %r9,0x8(%rsp)
 3c96098:	mov    %r8,0x28(%rsp)
 3c9609d:	mov    %rdx,0x18(%rsp)
 3c960a2:	mov    %rcx,0x20(%rsp)
 3c960a7:	vmovdqu64 %zmm2,0x1e0(%rsp)
 3c960b2:	vmovdqu64 %zmm6,0x1a0(%rsp)
 3c960bd:	vmovdqu64 %zmm7,0x160(%rsp)
 3c960c8:	vmovdqu64 %zmm8,0x120(%rsp)
 3c960d3:	kmovw  %k4,0x6(%rsp)
 3c960d9:	vmovdqu64 %zmm9,0xe0(%rsp)
 3c960e4:	kmovw  %k3,0x4(%rsp)
 3c960ea:	kmovw  %k5,0x2(%rsp)
 3c960f0:	vmovdqu64 %zmm5,0xa0(%rsp)
 3c960fb:	vmovdqu64 %zmm10,0x60(%rsp)
 3c96106:	kmovw  %k6,(%rsp)
 3c9610b:	mov    %eax,%esi
 3c9610d:	call   3c961a3 <foreign_debug_strings_further>
 3c96112:	vmovdqu64 0x60(%rsp),%zmm10
 3c9611d:	vmovdqu64 0xa0(%rsp),%zmm5
 3c96128:	vmovdqu64 0xe0(%rsp),%zmm9
 3c96133:	vmovdqu64 0x120(%rsp),%zmm8
 3c9613e:	vmovdqu64 0x160(%rsp),%zmm7
 3c96149:	vmovdqu64 0x1a0(%rsp),%zmm6
 3c96154:	vmovdqu64 0x1e0(%rsp),%zmm2
 3c9615f:	kmovw  (%rsp),%k6
 3c96164:	kmovw  0x2(%rsp),%k5
 3c9616a:	kmovw  0x4(%rsp),%k3
 3c96170:	kmovw  0x6(%rsp),%k4
 3c96176:	mov    0x10(%rsp),%rsi
 3c9617b:	mov    0x20(%rsp),%rcx
 3c96180:	mov    0x18(%rsp),%rdx
 3c96185:	mov    0x28(%rsp),%r8
 3c9618a:	mov    0x8(%rsp),%r9
 3c9618f:	or     %r13b,%al
 3c96192:	mov    %eax,%r13d
 3c96195:	cmp    %r12b,%r13b
 3c96198:	je     3c95d76 <foreign_debug_check_mixed_batch+0x1e6>
 3c9619e:	jmp    3c95e00 <foreign_debug_check_mixed_batch+0x270>
