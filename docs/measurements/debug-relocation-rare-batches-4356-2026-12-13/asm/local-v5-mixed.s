0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x1f8,%rsp
 3c95ba1:	vmovdqa64 %zmm0,%zmm6
 3c95ba7:	vpxor  %xmm0,%xmm0,%xmm0
 3c95bab:	vmovdqu %ymm0,0x10(%rdi)
 3c95bb0:	vmovdqu %ymm0,(%rdi)
 3c95bb4:	vpandq -0x384f546(%rip){1to8},%zmm1,%zmm0        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95bbe:	vpbroadcastq -0x384f5b0(%rip),%zmm3        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bc8:	mov    $0xff,%eax
 3c95bcd:	vpbroadcastq -0x384f5a7(%rip),%zmm8        # 446630 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95bd7:	vpsrlq $0x20,%zmm1,%zmm1
 3c95bde:	vmovdqa64 %zmm2,%zmm7
 3c95be4:	mov    %rdi,%rbx
 3c95be7:	bzhi   %r8d,%eax,%r11d
 3c95bec:	kmovd  %r11d,%k3
 3c95bf1:	vptestmq %zmm1,%zmm1,%k4{%k3}
 3c95bf7:	vpsllvq %zmm0,%zmm3,%zmm9
 3c95bfd:	kmovd  %k4,%r10d
 3c95c01:	vpxor  %xmm0,%xmm0,%xmm0
 3c95c05:	vptestmq -0x384f5e7(%rip){1to8},%zmm9,%k1{%k3}        # 446628 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c0f:	vptestmq -0x384f5f9(%rip){1to8},%zmm9,%k0{%k3}        # 446620 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c19:	vpbroadcastq -0x384f5eb(%rip),%zmm8{%k1}        # 446638 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95c23:	kmovd  %k0,%eax
 3c95c27:	cmp    %r11b,%al
 3c95c2a:	jne    3c95ccb <foreign_debug_check_mixed_batch+0x13b>
 3c95c30:	vpbroadcastq 0x10(%rsi),%zmm2
 3c95c37:	vpsllq $0x3f,%zmm9,%zmm4
 3c95c3e:	vpmovq2m %zmm4,%k0
 3c95c44:	vpsubq %zmm6,%zmm2,%zmm3
 3c95c4a:	vpcmpnltuq %zmm6,%zmm2,%k1
 3c95c51:	vpcmpleuq %zmm3,%zmm8,%k1{%k1}
 3c95c58:	korb   %k0,%k1,%k0
 3c95c5c:	kandb  %k3,%k0,%k0
 3c95c60:	kmovd  %k0,%eax
 3c95c64:	cmp    %r11b,%al
 3c95c67:	jne    3c95ccb <foreign_debug_check_mixed_batch+0x13b>
 3c95c69:	mov    (%rsi),%rax
 3c95c6c:	vpxor  %xmm4,%xmm4,%xmm4
 3c95c70:	mov    0x80(%rax),%eax
 3c95c76:	vpbroadcastq %rax,%zmm2
 3c95c7c:	vpcmpgtq %zmm1,%zmm2,%k0{%k3}
 3c95c82:	kmovd  %k0,%edi
 3c95c86:	cmp    %r11b,%dil
 3c95c89:	sete   %al
 3c95c8c:	test   %r10b,%r10b
 3c95c8f:	je     3c95cd1 <foreign_debug_check_mixed_batch+0x141>
 3c95c91:	cmp    %r11b,%dil
 3c95c94:	jne    3c95cd1 <foreign_debug_check_mixed_batch+0x141>
 3c95c96:	cmp    $0xff,%r10b
 3c95c9a:	jne    3c95f13 <foreign_debug_check_mixed_batch+0x383>
 3c95ca0:	vpbroadcastq %xmm1,%zmm2
 3c95ca6:	vpcmpneqq %zmm2,%zmm1,%k0
 3c95cad:	kmovd  %k0,%eax
 3c95cb1:	test   %al,%al
 3c95cb3:	jne    3c95f13 <foreign_debug_check_mixed_batch+0x383>
 3c95cb9:	mov    0xc(%rdx),%eax
 3c95cbc:	mov    0x20(%rsi),%rdi
 3c95cc0:	vpbroadcastq (%rdi,%rax,8),%zmm4
 3c95cc7:	mov    $0x1,%al
 3c95cc9:	jmp    3c95cd1 <foreign_debug_check_mixed_batch+0x141>
 3c95ccb:	xor    %eax,%eax
 3c95ccd:	vpxor  %xmm4,%xmm4,%xmm4
 3c95cd1:	vpsllq $0x3f,%zmm9,%zmm1
 3c95cd8:	vpsrlq $0x3d,%zmm4,%zmm5
 3c95cdf:	vpcmpgtq %zmm1,%zmm0,%k0{%k3}
 3c95ce5:	kmovd  %k0,%r12d
 3c95ce9:	vptestmq -0x384f6b3(%rip){1to8},%zmm9,%k0{%k3}        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95cf3:	mov    %r12d,%r15d
 3c95cf6:	not    %r15b
 3c95cf9:	and    %r11b,%r15b
 3c95cfc:	mov    %r15d,%edi
 3c95cff:	and    %r10b,%dil
 3c95d02:	kmovd  %edi,%k5
 3c95d06:	kmovd  %k0,%r13d
 3c95d0a:	test   %al,%al
 3c95d0c:	je     3c95dbc <foreign_debug_check_mixed_batch+0x22c>
 3c95d12:	vpcmpeqq -0x384f6c4(%rip){1to8},%zmm5,%k1{%k5}        # 446658 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d1c:	kmovd  %k1,%r14d
 3c95d20:	test   %r14b,%r14b
 3c95d23:	je     3c95dbc <foreign_debug_check_mixed_batch+0x22c>
 3c95d29:	vpsrlq $0x20,%zmm4,%zmm0
 3c95d30:	vpandq -0x384f6d2(%rip){1to8},%zmm0,%zmm0        # 446668 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d3a:	vpandq -0x384f6cc(%rip){1to8},%zmm4,%zmm2        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d44:	movzbl %r14b,%eax
 3c95d48:	vptestmq -0x384f6f2(%rip){1to8},%zmm4,%k2{%k1}        # 446660 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d52:	mov    0x30(%rsi),%rdi
 3c95d56:	mov    %rbx,%rbp
 3c95d59:	tzcnt  %eax,%eax
 3c95d5d:	vpbroadcastq %rax,%zmm3
 3c95d63:	vpermq %zmm0,%zmm3,%zmm3
 3c95d69:	vpaddq %zmm7,%zmm2,%zmm1
 3c95d6f:	vmovq  %xmm3,%rax
 3c95d74:	vmovdqa64 %zmm2,%zmm1{%k2}
 3c95d7a:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d80:	lea    (%rax,%rax,4),%rax
 3c95d84:	shl    $0x4,%rax
 3c95d88:	vpcmpleuq 0x10(%rdi,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d91:	kmovd  %k0,%ebx
 3c95d95:	knotb  %k1,%k0
 3c95d99:	kmovd  %k0,%eax
 3c95d9d:	and    %r14b,%al
 3c95da0:	jne    3c960bc <foreign_debug_check_mixed_batch+0x52c>
 3c95da6:	cmp    %r14b,%bl
 3c95da9:	mov    %rbp,%rbx
 3c95dac:	jne    3c95e4a <foreign_debug_check_mixed_batch+0x2ba>
 3c95db2:	and    %r13b,%r14b
 3c95db5:	je     3c95dc4 <foreign_debug_check_mixed_batch+0x234>
 3c95db7:	jmp    3c95e4a <foreign_debug_check_mixed_batch+0x2ba>
 3c95dbc:	test   %al,%al
 3c95dbe:	je     3c95e4a <foreign_debug_check_mixed_batch+0x2ba>
 3c95dc4:	vpcmpeqq -0x384f7b6(%rip){1to8},%zmm5,%k1{%k5}        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95dce:	vpcmpeqq -0x384f7a8(%rip){1to8},%zmm5,%k0{%k4}        # 446630 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95dd8:	kmovd  %k1,%edi
 3c95ddc:	kmovd  %k0,%eax
 3c95de0:	and    %dil,%r13b
 3c95de3:	or     %al,%r13b
 3c95de6:	jne    3c95e4a <foreign_debug_check_mixed_batch+0x2ba>
 3c95de8:	vpandq -0x384f7a2(%rip){1to8},%zmm4,%zmm0        # 446650 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95df2:	vptestmq -0x384f7b4(%rip){1to8},%zmm9,%k2{%k3}        # 446648 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95dfc:	vptestmq -0x384f7de(%rip){1to8},%zmm9,%k0{%k3}        # 446628 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95e06:	not    %r10b
 3c95e09:	kmovd  %r10d,%k3
 3c95e0e:	or     %dil,%r10b
 3c95e11:	vmovdqa64 %zmm7,%zmm1{%k3}{z}
 3c95e17:	vpaddq %zmm7,%zmm0,%zmm1{%k1}
 3c95e1d:	kmovd  %k0,%eax
 3c95e21:	vpaddq -0x384f7bb(%rip){1to8},%zmm1,%zmm1{%k2}        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e2b:	mov    %eax,%edi
 3c95e2d:	vpcmpnleuq -0x384f7c0(%rip){1to8},%zmm1,%k0        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e38:	not    %dil
 3c95e3b:	and    %r15b,%dil
 3c95e3e:	and    %r10b,%dil
 3c95e41:	kmovd  %k0,%r10d
 3c95e45:	test   %dil,%r10b
 3c95e48:	je     3c95e90 <foreign_debug_check_mixed_batch+0x300>
 3c95e4a:	mov    %r8d,%eax
 3c95e4d:	add    %rcx,%rax
 3c95e50:	lea    0x40(%rsp),%rdi
 3c95e55:	mov    %rcx,%rdx
 3c95e58:	mov    %r9,%r8
 3c95e5b:	mov    %rax,%rcx
 3c95e5e:	vzeroupper
 3c95e61:	call   3c951e0 <foreign_debug_check>
 3c95e66:	vmovdqu 0x50(%rsp),%ymm1
 3c95e6c:	vmovdqu 0x40(%rsp),%ymm0
 3c95e72:	vmovdqu %ymm1,0x10(%rbx)
 3c95e77:	vmovdqu %ymm0,(%rbx)
 3c95e7b:	add    $0x1f8,%rsp
 3c95e82:	pop    %rbx
 3c95e83:	pop    %r12
 3c95e85:	pop    %r13
 3c95e87:	pop    %r14
 3c95e89:	pop    %r15
 3c95e8b:	pop    %rbp
 3c95e8c:	vzeroupper
 3c95e8f:	ret
 3c95e90:	vpaddq %zmm6,%zmm8,%zmm1
 3c95e96:	test   %r12b,%r12b
 3c95e99:	jne    3c96099 <foreign_debug_check_mixed_batch+0x509>
 3c95e9f:	vmovdqa64 -0x38579a9(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95ea9:	dec    %r8d
 3c95eac:	shr    $1,%r11b
 3c95eaf:	mov    (%rdx),%rsi
 3c95eb2:	lea    (%r8,%r8,2),%rdi
 3c95eb6:	mov    (%rdx,%rdi,8),%rdx
 3c95eba:	vpermq %zmm6,%zmm0,%zmm0
 3c95ec0:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95ec7:	kmovd  %k0,%ecx
 3c95ecb:	and    %r11b,%cl
 3c95ece:	cmpq   $0xffffffffffffffff,(%r9)
 3c95ed2:	jne    3c95ed7 <foreign_debug_check_mixed_batch+0x347>
 3c95ed4:	mov    %rsi,(%r9)
 3c95ed7:	movzbl %al,%eax
 3c95eda:	xor    %edi,%edi
 3c95edc:	bt     %r8d,%eax
 3c95ee0:	mov    0x8(%r9),%r8
 3c95ee4:	setb   %dil
 3c95ee8:	lea    0x4(%rdx,%rdi,4),%rax
 3c95eed:	mov    $0xffffffffffffffff,%rdi
 3c95ef4:	cmp    %r8,%rsi
 3c95ef7:	cmovb  %rdi,%rax
 3c95efb:	cmp    %cl,%r11b
 3c95efe:	cmovne %rdi,%rax
 3c95f02:	cmp    $0xffffffffffffffff,%r8
 3c95f06:	cmove  %r8,%rax
 3c95f0a:	mov    %rax,0x8(%r9)
 3c95f0e:	jmp    3c95e7b <foreign_debug_check_mixed_batch+0x2eb>
 3c95f13:	mov    0x20(%rsi),%rax
 3c95f17:	cmp    $0xff,%r10b
 3c95f1b:	je     3c95f28 <foreign_debug_check_mixed_batch+0x398>
 3c95f1d:	test   $0x1,%r10b
 3c95f21:	jne    3c95f96 <foreign_debug_check_mixed_batch+0x406>
 3c95f23:	xor    %r13d,%r13d
 3c95f26:	jmp    3c95f9d <foreign_debug_check_mixed_batch+0x40d>
 3c95f28:	mov    $0x410,%di
 3c95f2c:	vmovdqa -0x384e314(%rip),%ymm5        # 447c20 <foreign_order_sort.masks8+0x1300>
 3c95f34:	vmovdqa -0x384e33c(%rip),%ymm1        # 447c00 <foreign_order_sort.masks8+0x12e0>
 3c95f3c:	kmovd  %edi,%k1
 3c95f40:	mov    $0x4104,%di
 3c95f44:	vmovdqu32 0x8c(%rdx),%zmm2{%k1}{z}
 3c95f4e:	kmovd  %edi,%k1
 3c95f52:	mov    $0x1041,%di
 3c95f56:	vmovdqu32 0x4c(%rdx),%zmm3{%k1}{z}
 3c95f60:	kmovd  %edi,%k1
 3c95f64:	vmovdqu32 0xc(%rdx),%zmm4{%k1}{z}
 3c95f6e:	kxnorb %k0,%k0,%k1
 3c95f72:	vpermi2d %zmm3,%zmm4,%zmm5
 3c95f78:	vpxor  %xmm4,%xmm4,%xmm4
 3c95f7c:	vpermt2d %zmm2,%zmm1,%zmm5
 3c95f82:	vpmovzxdq %ymm5,%zmm1
 3c95f88:	vpgatherqq (%rax,%zmm1,8),%zmm4{%k1}
 3c95f8f:	mov    $0x1,%al
 3c95f91:	jmp    3c95cd1 <foreign_debug_check_mixed_batch+0x141>
 3c95f96:	mov    0xc(%rdx),%edi
 3c95f99:	mov    (%rax,%rdi,8),%r13
 3c95f9d:	mov    %r10d,%ebp
 3c95fa0:	test   $0x2,%r10b
 3c95fa4:	jne    3c95fab <foreign_debug_check_mixed_batch+0x41b>
 3c95fa6:	xor    %r10d,%r10d
 3c95fa9:	jmp    3c95fb3 <foreign_debug_check_mixed_batch+0x423>
 3c95fab:	mov    0x24(%rdx),%r10d
 3c95faf:	mov    (%rax,%r10,8),%r10
 3c95fb3:	mov    %r11d,(%rsp)
 3c95fb7:	test   $0x4,%bpl
 3c95fbb:	jne    3c95fc1 <foreign_debug_check_mixed_batch+0x431>
 3c95fbd:	xor    %edi,%edi
 3c95fbf:	jmp    3c95fc9 <foreign_debug_check_mixed_batch+0x439>
 3c95fc1:	mov    0x3c(%rdx),%r11d
 3c95fc5:	mov    (%rax,%r11,8),%rdi
 3c95fc9:	mov    %rbx,0x38(%rsp)
 3c95fce:	test   $0x8,%bpl
 3c95fd2:	jne    3c95fd9 <foreign_debug_check_mixed_batch+0x449>
 3c95fd4:	xor    %r15d,%r15d
 3c95fd7:	jmp    3c95fe0 <foreign_debug_check_mixed_batch+0x450>
 3c95fd9:	mov    0x54(%rdx),%ebx
 3c95fdc:	mov    (%rax,%rbx,8),%r15
 3c95fe0:	test   $0x10,%bpl
 3c95fe4:	jne    3c95feb <foreign_debug_check_mixed_batch+0x45b>
 3c95fe6:	xor    %r14d,%r14d
 3c95fe9:	jmp    3c95ff2 <foreign_debug_check_mixed_batch+0x462>
 3c95feb:	mov    0x6c(%rdx),%ebx
 3c95fee:	mov    (%rax,%rbx,8),%r14
 3c95ff2:	test   $0x20,%bpl
 3c95ff6:	jne    3c95ffd <foreign_debug_check_mixed_batch+0x46d>
 3c95ff8:	xor    %r12d,%r12d
 3c95ffb:	jmp    3c96007 <foreign_debug_check_mixed_batch+0x477>
 3c95ffd:	mov    0x84(%rdx),%ebx
 3c96003:	mov    (%rax,%rbx,8),%r12
 3c96007:	test   $0x40,%bpl
 3c9600b:	jne    3c96011 <foreign_debug_check_mixed_batch+0x481>
 3c9600d:	xor    %ebx,%ebx
 3c9600f:	jmp    3c9601b <foreign_debug_check_mixed_batch+0x48b>
 3c96011:	mov    0x9c(%rdx),%ebx
 3c96017:	mov    (%rax,%rbx,8),%rbx
 3c9601b:	test   %bpl,%bpl
 3c9601e:	js     3c96024 <foreign_debug_check_mixed_batch+0x494>
 3c96020:	xor    %eax,%eax
 3c96022:	jmp    3c9603b <foreign_debug_check_mixed_batch+0x4ab>
 3c96024:	mov    %r10,%r11
 3c96027:	mov    %r13,%r10
 3c9602a:	mov    0xb4(%rdx),%r13d
 3c96031:	mov    (%rax,%r13,8),%rax
 3c96035:	mov    %r10,%r13
 3c96038:	mov    %r11,%r10
 3c9603b:	vmovq  %rax,%xmm1
 3c96040:	vmovq  %rbx,%xmm2
 3c96045:	vmovq  %r14,%xmm3
 3c9604a:	mov    0x38(%rsp),%rbx
 3c9604f:	mov    (%rsp),%r11d
 3c96053:	vmovq  %r13,%xmm4
 3c96058:	mov    $0x1,%al
 3c9605a:	vpunpcklqdq %xmm1,%xmm2,%xmm1
 3c9605e:	vmovq  %r12,%xmm2
 3c96063:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c96067:	vmovq  %rdi,%xmm3
 3c9606c:	vinserti128 $0x1,%xmm1,%ymm2,%ymm1
 3c96072:	vmovq  %r15,%xmm2
 3c96077:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c9607b:	vmovq  %r10,%xmm3
 3c96080:	mov    %ebp,%r10d
 3c96083:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c96087:	vinserti128 $0x1,%xmm2,%ymm3,%ymm2
 3c9608d:	vinserti64x4 $0x1,%ymm1,%zmm2,%zmm4
 3c96094:	jmp    3c95cd1 <foreign_debug_check_mixed_batch+0x141>
 3c96099:	movzbl %r15b,%esi
 3c9609d:	mov    %r9,%rdi
 3c960a0:	vmovdqa64 %zmm6,%zmm0
 3c960a6:	add    $0x1f8,%rsp
 3c960ad:	pop    %rbx
 3c960ae:	pop    %r12
 3c960b0:	pop    %r13
 3c960b2:	pop    %r14
 3c960b4:	pop    %r15
 3c960b6:	pop    %rbp
 3c960b7:	jmp    3c96228 <foreign_debug_checked_fields>
 3c960bc:	movzbl %al,%eax
 3c960bf:	mov    %rsi,0x30(%rsp)
 3c960c4:	mov    %rsi,%rdi
 3c960c7:	mov    %r9,0x28(%rsp)
 3c960cc:	mov    %r8,0x18(%rsp)
 3c960d1:	mov    %rdx,0x20(%rsp)
 3c960d6:	mov    %rcx,0x10(%rsp)
 3c960db:	vmovdqu64 %zmm6,0x1b0(%rsp)
 3c960e6:	mov    %r11d,(%rsp)
 3c960ea:	vmovdqu64 %zmm7,0x170(%rsp)
 3c960f5:	vmovdqu64 %zmm8,0x130(%rsp)
 3c96100:	mov    %r10d,0xc(%rsp)
 3c96105:	vmovdqu64 %zmm9,0xf0(%rsp)
 3c96110:	kmovw  %k3,0xa(%rsp)
 3c96116:	kmovw  %k4,0x8(%rsp)
 3c9611c:	vmovdqu64 %zmm4,0xb0(%rsp)
 3c96127:	vmovdqu64 %zmm5,0x70(%rsp)
 3c96132:	kmovw  %k5,0x6(%rsp)
 3c96138:	mov    %eax,%esi
 3c9613a:	call   3c961ca <foreign_debug_strings_further>
 3c9613f:	vmovdqu64 0x70(%rsp),%zmm5
 3c9614a:	vmovdqu64 0xb0(%rsp),%zmm4
 3c96155:	vmovdqu64 0xf0(%rsp),%zmm9
 3c96160:	vmovdqu64 0x130(%rsp),%zmm8
 3c9616b:	vmovdqu64 0x170(%rsp),%zmm7
 3c96176:	vmovdqu64 0x1b0(%rsp),%zmm6
 3c96181:	kmovw  0x6(%rsp),%k5
 3c96187:	kmovw  0x8(%rsp),%k4
 3c9618d:	kmovw  0xa(%rsp),%k3
 3c96193:	mov    0xc(%rsp),%r10d
 3c96198:	mov    (%rsp),%r11d
 3c9619c:	mov    0x30(%rsp),%rsi
 3c961a1:	mov    0x10(%rsp),%rcx
 3c961a6:	mov    0x20(%rsp),%rdx
 3c961ab:	mov    0x18(%rsp),%r8
 3c961b0:	mov    0x28(%rsp),%r9
 3c961b5:	or     %bl,%al
 3c961b7:	mov    %eax,%ebx
 3c961b9:	cmp    %r14b,%bl
 3c961bc:	mov    %rbp,%rbx
 3c961bf:	je     3c95db2 <foreign_debug_check_mixed_batch+0x222>
 3c961c5:	jmp    3c95e4a <foreign_debug_check_mixed_batch+0x2ba>
