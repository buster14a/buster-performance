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
 3c95c8e:	vpxor  %xmm4,%xmm4,%xmm4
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
 3c95cb9:	jne    3c95e5f <foreign_debug_check_mixed_batch+0x29f>
 3c95cbf:	vpbroadcastq %xmm1,%zmm2
 3c95cc5:	vpcmpneqq %zmm2,%zmm1,%k0
 3c95ccc:	kmovd  %k0,%eax
 3c95cd0:	test   %al,%al
 3c95cd2:	jne    3c95e5f <foreign_debug_check_mixed_batch+0x29f>
 3c95cd8:	mov    0xc(%rsi),%eax
 3c95cdb:	mov    0x20(%rdi),%r8
 3c95cdf:	vpbroadcastq (%r8,%rax,8),%zmm4
 3c95ce6:	jmp    3c96098 <foreign_debug_check_mixed_batch+0x4d8>
 3c95ceb:	xor    %eax,%eax
 3c95ced:	vpxor  %xmm4,%xmm4,%xmm4
 3c95cf1:	mov    %r14d,%r8d
 3c95cf4:	vpsllq $0x3f,%zmm10,%zmm1
 3c95cfb:	vpsrlq $0x3d,%zmm4,%zmm5
 3c95d02:	vpcmpgtq %zmm1,%zmm0,%k0{%k3}
 3c95d08:	and    %bpl,%r8b
 3c95d0b:	kmovd  %k0,%r12d
 3c95d0f:	kmovd  %r8d,%k6
 3c95d14:	test   %al,%al
 3c95d16:	je     3c95dc0 <foreign_debug_check_mixed_batch+0x200>
 3c95d1c:	vpcmpeqq -0x384f68e(%rip){1to8},%zmm5,%k1{%k6}        # 446698 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d26:	kmovd  %k1,%r13d
 3c95d2a:	test   %r13b,%r13b
 3c95d2d:	je     3c95dc0 <foreign_debug_check_mixed_batch+0x200>
 3c95d33:	vpsrlq $0x20,%zmm4,%zmm0
 3c95d3a:	vpandq -0x384f69c(%rip){1to8},%zmm0,%zmm0        # 4466a8 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d44:	vpandq -0x384f696(%rip){1to8},%zmm4,%zmm2        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d4e:	movzbl %r13b,%eax
 3c95d52:	vptestmq -0x384f6bc(%rip){1to8},%zmm4,%k2{%k1}        # 4466a0 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d5c:	mov    0x30(%rdi),%r8
 3c95d60:	tzcnt  %eax,%eax
 3c95d64:	vpbroadcastq %rax,%zmm3
 3c95d6a:	vpermq %zmm0,%zmm3,%zmm3
 3c95d70:	vpaddq %zmm7,%zmm2,%zmm1
 3c95d76:	vmovq  %xmm3,%rax
 3c95d7b:	vmovdqa64 %zmm2,%zmm1{%k2}
 3c95d81:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d87:	lea    (%rax,%rax,4),%rax
 3c95d8b:	shl    $0x4,%rax
 3c95d8f:	vpcmpleuq 0x10(%r8,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d98:	kmovd  %k0,%ebx
 3c95d9c:	knotb  %k1,%k0
 3c95da0:	kmovd  %k0,%eax
 3c95da4:	and    %r13b,%al
 3c95da7:	jne    3c960bc <foreign_debug_check_mixed_batch+0x4fc>
 3c95dad:	cmp    %r13b,%bl
 3c95db0:	jne    3c95e43 <foreign_debug_check_mixed_batch+0x283>
 3c95db6:	and    %r15b,%r13b
 3c95db9:	je     3c95dc4 <foreign_debug_check_mixed_batch+0x204>
 3c95dbb:	jmp    3c95e43 <foreign_debug_check_mixed_batch+0x283>
 3c95dc0:	test   %al,%al
 3c95dc2:	je     3c95e43 <foreign_debug_check_mixed_batch+0x283>
 3c95dc4:	vpcmpeqq -0x384f74e(%rip){1to8},%zmm5,%k0        # 446680 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95dce:	ktestb %k0,%k5
 3c95dd2:	jne    3c95e43 <foreign_debug_check_mixed_batch+0x283>
 3c95dd4:	vpcmpeqq -0x384f786(%rip){1to8},%zmm5,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95dde:	kmovd  %k1,%r8d
 3c95de2:	test   %r15b,%r8b
 3c95de5:	jne    3c95e43 <foreign_debug_check_mixed_batch+0x283>
 3c95de7:	vpandq -0x384f761(%rip){1to8},%zmm4,%zmm0        # 446690 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95df1:	vptestmq -0x384f783(%rip){1to8},%zmm10,%k2{%k3}        # 446678 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95dfb:	not    %r14b
 3c95dfe:	kmovd  %k4,%eax
 3c95e02:	kmovd  %r14d,%k3
 3c95e07:	or     %r8b,%r14b
 3c95e0a:	mov    %eax,%r8d
 3c95e0d:	vmovdqa64 %zmm7,%zmm1{%k3}{z}
 3c95e13:	or     %r12b,%r8b
 3c95e16:	and    %bpl,%r14b
 3c95e19:	not    %r8b
 3c95e1c:	and    %r8b,%r14b
 3c95e1f:	vpaddq %zmm7,%zmm0,%zmm1{%k1}
 3c95e25:	vpaddq -0x384f77f(%rip){1to8},%zmm1,%zmm1{%k2}        # 4466b0 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e2f:	vpcmpnleuq -0x384f782(%rip){1to8},%zmm1,%k0        # 4466b8 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e3a:	kmovd  %k0,%r8d
 3c95e3e:	test   %r14b,%r8b
 3c95e41:	je     3c95ea7 <foreign_debug_check_mixed_batch+0x2e7>
 3c95e43:	test   %r12b,%r12b
 3c95e46:	jne    3c95e7f <foreign_debug_check_mixed_batch+0x2bf>
 3c95e48:	xor    %eax,%eax
 3c95e4a:	add    $0x1f8,%rsp
 3c95e51:	pop    %rbx
 3c95e52:	pop    %r12
 3c95e54:	pop    %r13
 3c95e56:	pop    %r14
 3c95e58:	pop    %r15
 3c95e5a:	pop    %rbp
 3c95e5b:	vzeroupper
 3c95e5e:	ret
 3c95e5f:	mov    0x20(%rdi),%rax
 3c95e63:	cmp    $0xff,%r14b
 3c95e67:	je     3c95f2d <foreign_debug_check_mixed_batch+0x36d>
 3c95e6d:	test   $0x1,%r14b
 3c95e71:	jne    3c95f9f <foreign_debug_check_mixed_batch+0x3df>
 3c95e77:	xor    %r8d,%r8d
 3c95e7a:	jmp    3c95fa7 <foreign_debug_check_mixed_batch+0x3e7>
 3c95e7f:	vmovdqa64 %zmm6,%zmm0
 3c95e85:	vmovdqa64 %zmm8,%zmm1
 3c95e8b:	vmovdqa64 %zmm7,%zmm2
 3c95e91:	add    $0x1f8,%rsp
 3c95e98:	pop    %rbx
 3c95e99:	pop    %r12
 3c95e9b:	pop    %r13
 3c95e9d:	pop    %r14
 3c95e9f:	pop    %r15
 3c95ea1:	pop    %rbp
 3c95ea2:	jmp    3c9622d <foreign_debug_check_skipping_batch>
 3c95ea7:	vpaddq %zmm6,%zmm9,%zmm1
 3c95ead:	test   %r12b,%r12b
 3c95eb0:	jne    3c9609f <foreign_debug_check_mixed_batch+0x4df>
 3c95eb6:	vmovdqa64 -0x38579c0(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95ec0:	dec    %edx
 3c95ec2:	shr    $1,%ebp
 3c95ec4:	mov    (%rsi),%r8
 3c95ec7:	lea    (%rdx,%rdx,2),%r9
 3c95ecb:	mov    (%rsi,%r9,8),%rsi
 3c95ecf:	vpermq %zmm6,%zmm0,%zmm0
 3c95ed5:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95edc:	kmovd  %k0,%edi
 3c95ee0:	and    %bpl,%dil
 3c95ee3:	cmpq   $0xffffffffffffffff,(%rcx)
 3c95ee7:	jne    3c95eec <foreign_debug_check_mixed_batch+0x32c>
 3c95ee9:	mov    %r8,(%rcx)
 3c95eec:	movzbl %al,%eax
 3c95eef:	xor    %r9d,%r9d
 3c95ef2:	bt     %edx,%eax
 3c95ef5:	setb   %r9b
 3c95ef9:	lea    0x4(%rsi,%r9,4),%rax
 3c95efe:	mov    0x8(%rcx),%r9
 3c95f02:	movzbl %dil,%esi
 3c95f06:	mov    $0xffffffffffffffff,%rdi
 3c95f0d:	cmp    %r9,%r8
 3c95f10:	cmovb  %rdi,%rax
 3c95f14:	cmp    %esi,%ebp
 3c95f16:	cmovne %rdi,%rax
 3c95f1a:	cmp    $0xffffffffffffffff,%r9
 3c95f1e:	cmove  %r9,%rax
 3c95f22:	mov    %rax,0x8(%rcx)
 3c95f26:	mov    $0x1,%al
 3c95f28:	jmp    3c95e4a <foreign_debug_check_mixed_batch+0x28a>
 3c95f2d:	mov    $0x410,%r8w
 3c95f32:	vmovdqa -0x384e25a(%rip),%ymm5        # 447ce0 <foreign_order_sort.masks8+0x1300>
 3c95f3a:	vmovdqa -0x384e282(%rip),%ymm1        # 447cc0 <foreign_order_sort.masks8+0x12e0>
 3c95f42:	kmovd  %r8d,%k1
 3c95f47:	mov    $0x4104,%r8w
 3c95f4c:	vmovdqu32 0x8c(%rsi),%zmm2{%k1}{z}
 3c95f56:	kmovd  %r8d,%k1
 3c95f5b:	mov    $0x1041,%r8w
 3c95f60:	vmovdqu32 0x4c(%rsi),%zmm3{%k1}{z}
 3c95f6a:	kmovd  %r8d,%k1
 3c95f6f:	vmovdqu32 0xc(%rsi),%zmm4{%k1}{z}
 3c95f79:	kxnorb %k0,%k0,%k1
 3c95f7d:	vpermi2d %zmm3,%zmm4,%zmm5
 3c95f83:	vpxor  %xmm4,%xmm4,%xmm4
 3c95f87:	vpermt2d %zmm2,%zmm1,%zmm5
 3c95f8d:	vpmovzxdq %ymm5,%zmm1
 3c95f93:	vpgatherqq (%rax,%zmm1,8),%zmm4{%k1}
 3c95f9a:	jmp    3c96098 <foreign_debug_check_mixed_batch+0x4d8>
 3c95f9f:	mov    0xc(%rsi),%r8d
 3c95fa3:	mov    (%rax,%r8,8),%r8
 3c95fa7:	test   $0x2,%r14b
 3c95fab:	jne    3c95fb2 <foreign_debug_check_mixed_batch+0x3f2>
 3c95fad:	xor    %r9d,%r9d
 3c95fb0:	jmp    3c95fba <foreign_debug_check_mixed_batch+0x3fa>
 3c95fb2:	mov    0x24(%rsi),%r9d
 3c95fb6:	mov    (%rax,%r9,8),%r9
 3c95fba:	test   $0x4,%r14b
 3c95fbe:	jne    3c95fc5 <foreign_debug_check_mixed_batch+0x405>
 3c95fc0:	xor    %r10d,%r10d
 3c95fc3:	jmp    3c95fcd <foreign_debug_check_mixed_batch+0x40d>
 3c95fc5:	mov    0x3c(%rsi),%r10d
 3c95fc9:	mov    (%rax,%r10,8),%r10
 3c95fcd:	test   $0x8,%r14b
 3c95fd1:	jne    3c95fd8 <foreign_debug_check_mixed_batch+0x418>
 3c95fd3:	xor    %r11d,%r11d
 3c95fd6:	jmp    3c95fe0 <foreign_debug_check_mixed_batch+0x420>
 3c95fd8:	mov    0x54(%rsi),%r11d
 3c95fdc:	mov    (%rax,%r11,8),%r11
 3c95fe0:	test   $0x10,%r14b
 3c95fe4:	jne    3c95fea <foreign_debug_check_mixed_batch+0x42a>
 3c95fe6:	xor    %ebx,%ebx
 3c95fe8:	jmp    3c95ff1 <foreign_debug_check_mixed_batch+0x431>
 3c95fea:	mov    0x6c(%rsi),%ebx
 3c95fed:	mov    (%rax,%rbx,8),%rbx
 3c95ff1:	test   $0x20,%r14b
 3c95ff5:	jne    3c95ffc <foreign_debug_check_mixed_batch+0x43c>
 3c95ff7:	xor    %r12d,%r12d
 3c95ffa:	jmp    3c96007 <foreign_debug_check_mixed_batch+0x447>
 3c95ffc:	mov    0x84(%rsi),%r12d
 3c96003:	mov    (%rax,%r12,8),%r12
 3c96007:	test   $0x40,%r14b
 3c9600b:	jne    3c96012 <foreign_debug_check_mixed_batch+0x452>
 3c9600d:	xor    %r13d,%r13d
 3c96010:	jmp    3c9601d <foreign_debug_check_mixed_batch+0x45d>
 3c96012:	mov    0x9c(%rsi),%r13d
 3c96019:	mov    (%rax,%r13,8),%r13
 3c9601d:	test   %r14b,%r14b
 3c96020:	js     3c96026 <foreign_debug_check_mixed_batch+0x466>
 3c96022:	xor    %eax,%eax
 3c96024:	jmp    3c9604d <foreign_debug_check_mixed_batch+0x48d>
 3c96026:	mov    %r11,0x10(%rsp)
 3c9602b:	mov    %r10,%r11
 3c9602e:	mov    %r9,%r10
 3c96031:	mov    %r8,%r9
 3c96034:	mov    0xb4(%rsi),%r8d
 3c9603b:	mov    (%rax,%r8,8),%rax
 3c9603f:	mov    %r9,%r8
 3c96042:	mov    %r10,%r9
 3c96045:	mov    %r11,%r10
 3c96048:	mov    0x10(%rsp),%r11
 3c9604d:	vmovq  %rax,%xmm1
 3c96052:	vmovq  %r13,%xmm2
 3c96057:	vmovq  %rbx,%xmm3
 3c9605c:	vmovq  %r8,%xmm4
 3c96061:	vpunpcklqdq %xmm1,%xmm2,%xmm1
 3c96065:	vmovq  %r12,%xmm2
 3c9606a:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c9606e:	vmovq  %r10,%xmm3
 3c96073:	vinserti128 $0x1,%xmm1,%ymm2,%ymm1
 3c96079:	vmovq  %r11,%xmm2
 3c9607e:	vpunpcklqdq %xmm2,%xmm3,%xmm2
 3c96082:	vmovq  %r9,%xmm3
 3c96087:	vpunpcklqdq %xmm3,%xmm4,%xmm3
 3c9608b:	vinserti128 $0x1,%xmm2,%ymm3,%ymm2
 3c96091:	vinserti64x4 $0x1,%ymm1,%zmm2,%zmm4
 3c96098:	mov    $0x1,%al
 3c9609a:	jmp    3c95cf1 <foreign_debug_check_mixed_batch+0x131>
 3c9609f:	not    %r12b
 3c960a2:	mov    %rcx,%rdi
 3c960a5:	vmovdqa64 %zmm6,%zmm0
 3c960ab:	and    %bpl,%r12b
 3c960ae:	movzbl %r12b,%esi
 3c960b2:	call   3c967fc <foreign_debug_checked_fields>
 3c960b7:	jmp    3c95f26 <foreign_debug_check_mixed_batch+0x366>
 3c960bc:	mov    %rdi,0x10(%rsp)
 3c960c1:	movzbl %al,%eax
 3c960c4:	mov    0x10(%rsp),%rdi
 3c960c9:	mov    %rsi,0x28(%rsp)
 3c960ce:	mov    %eax,%esi
 3c960d0:	mov    %rcx,0x20(%rsp)
 3c960d5:	mov    %rdx,0x18(%rsp)
 3c960da:	vmovdqu64 %zmm6,0x1b0(%rsp)
 3c960e5:	vmovdqu64 %zmm7,0x170(%rsp)
 3c960f0:	vmovdqu64 %zmm8,0x130(%rsp)
 3c960fb:	vmovdqu64 %zmm9,0xf0(%rsp)
 3c96106:	vmovdqu64 %zmm10,0xb0(%rsp)
 3c96111:	kmovw  %k3,0xe(%rsp)
 3c96117:	kmovw  %k4,0xc(%rsp)
 3c9611d:	kmovw  %k5,0xa(%rsp)
 3c96123:	vmovdqu64 %zmm4,0x70(%rsp)
 3c9612e:	vmovdqu64 %zmm5,0x30(%rsp)
 3c96139:	kmovw  %k6,0x8(%rsp)
 3c9613f:	call   3c961cf <foreign_debug_strings_further>
 3c96144:	vmovdqu64 0x30(%rsp),%zmm5
 3c9614f:	vmovdqu64 0x70(%rsp),%zmm4
 3c9615a:	vmovdqu64 0xb0(%rsp),%zmm10
 3c96165:	vmovdqu64 0xf0(%rsp),%zmm9
 3c96170:	vmovdqu64 0x130(%rsp),%zmm8
 3c9617b:	vmovdqu64 0x170(%rsp),%zmm7
 3c96186:	vmovdqu64 0x1b0(%rsp),%zmm6
 3c96191:	kmovw  0x8(%rsp),%k6
 3c96197:	kmovw  0xa(%rsp),%k5
 3c9619d:	kmovw  0xc(%rsp),%k4
 3c961a3:	kmovw  0xe(%rsp),%k3
 3c961a9:	mov    0x10(%rsp),%rdi
 3c961ae:	mov    0x28(%rsp),%rsi
 3c961b3:	mov    0x18(%rsp),%rdx
 3c961b8:	mov    0x20(%rsp),%rcx
 3c961bd:	or     %bl,%al
 3c961bf:	mov    %eax,%ebx
 3c961c1:	cmp    %r13b,%bl
 3c961c4:	je     3c95db6 <foreign_debug_check_mixed_batch+0x1f6>
 3c961ca:	jmp    3c95e43 <foreign_debug_check_mixed_batch+0x283>
