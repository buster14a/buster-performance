0000000003c95bc0 <foreign_debug_check_mixed_batch>:
 3c95bc0:	push   %rbp
 3c95bc1:	push   %r15
 3c95bc3:	push   %r14
 3c95bc5:	push   %r13
 3c95bc7:	push   %r12
 3c95bc9:	push   %rbx
 3c95bca:	sub    $0x1b8,%rsp
 3c95bd1:	vpandq -0x384f563(%rip){1to8},%zmm1,%zmm3        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95bdb:	vpbroadcastq -0x384f5cd(%rip),%zmm4        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95be5:	mov    $0xff,%eax
 3c95bea:	vpbroadcastq -0x384f5b4(%rip),%zmm7        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bf4:	vmovdqa64 %zmm0,%zmm5
 3c95bfa:	vpsrlq $0x20,%zmm1,%zmm0
 3c95c01:	vpxor  %xmm6,%xmm6,%xmm6
 3c95c05:	bzhi   %edx,%eax,%ebx
 3c95c0a:	kmovd  %ebx,%k3
 3c95c0e:	vptestmq %zmm0,%zmm0,%k5{%k3}
 3c95c14:	vpsllvq %zmm3,%zmm4,%zmm8
 3c95c1a:	kmovd  %k5,%r15d
 3c95c1e:	vptestmq -0x384f608(%rip){1to8},%zmm8,%k0{%k3}        # 446620 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c28:	vptestmq -0x384f60a(%rip){1to8},%zmm8,%k4{%k3}        # 446628 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c32:	vpsllq $0x3f,%zmm8,%zmm1
 3c95c39:	kmovd  %k0,%eax
 3c95c3d:	vpmovq2m %zmm1,%k0
 3c95c43:	vpbroadcastq -0x384f605(%rip),%zmm7{%k4}        # 446648 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c4d:	kandb  %k3,%k0,%k1
 3c95c51:	kmovd  %k1,%r9d
 3c95c55:	vptestmq -0x384f62f(%rip){1to8},%zmm8,%k1{%k3}        # 446630 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c5f:	mov    %r9d,%ebp
 3c95c62:	not    %bpl
 3c95c65:	and    %bl,%bpl
 3c95c68:	kmovd  %k1,%r12d
 3c95c6c:	cmp    %bl,%al
 3c95c6e:	jne    3c95cfa <foreign_debug_check_mixed_batch+0x13a>
 3c95c74:	vpbroadcastq 0x10(%rdi),%zmm1
 3c95c7b:	vpsubq %zmm5,%zmm1,%zmm3
 3c95c81:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c95c88:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c95c8f:	korb   %k0,%k1,%k0
 3c95c93:	kandb  %k3,%k0,%k0
 3c95c97:	kmovd  %k0,%eax
 3c95c9b:	cmp    %bl,%al
 3c95c9d:	jne    3c95cfa <foreign_debug_check_mixed_batch+0x13a>
 3c95c9f:	mov    (%rdi),%rax
 3c95ca2:	mov    0x80(%rax),%eax
 3c95ca8:	vpbroadcastq %rax,%zmm1
 3c95cae:	vpcmpgtq %zmm0,%zmm1,%k0{%k3}
 3c95cb4:	kmovd  %k0,%eax
 3c95cb8:	cmp    %bl,%al
 3c95cba:	sete   %al
 3c95cbd:	jne    3c95cfc <foreign_debug_check_mixed_batch+0x13c>
 3c95cbf:	test   %r15b,%r15b
 3c95cc2:	je     3c95cfc <foreign_debug_check_mixed_batch+0x13c>
 3c95cc4:	cmp    $0xff,%r15b
 3c95cc8:	jne    3c95ed6 <foreign_debug_check_mixed_batch+0x316>
 3c95cce:	vpbroadcastq %xmm0,%zmm1
 3c95cd4:	vpcmpneqq %zmm1,%zmm0,%k0
 3c95cdb:	kmovd  %k0,%eax
 3c95cdf:	test   %al,%al
 3c95ce1:	jne    3c95ed6 <foreign_debug_check_mixed_batch+0x316>
 3c95ce7:	mov    0xc(%rsi),%eax
 3c95cea:	mov    0x20(%rdi),%r8
 3c95cee:	vpbroadcastq (%r8,%rax,8),%zmm6
 3c95cf5:	jmp    3c96070 <foreign_debug_check_mixed_batch+0x4b0>
 3c95cfa:	xor    %eax,%eax
 3c95cfc:	mov    %ebp,%r8d
 3c95cff:	vpsrlq $0x3d,%zmm6,%zmm9
 3c95d06:	and    %r15b,%r8b
 3c95d09:	kmovd  %r8d,%k6
 3c95d0e:	test   %al,%al
 3c95d10:	je     3c95dbc <foreign_debug_check_mixed_batch+0x1fc>
 3c95d16:	vpcmpeqq -0x384f6c8(%rip){1to8},%zmm9,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d20:	kmovd  %k1,%r13d
 3c95d24:	test   %r13b,%r13b
 3c95d27:	je     3c95dbc <foreign_debug_check_mixed_batch+0x1fc>
 3c95d2d:	vpsrlq $0x20,%zmm6,%zmm0
 3c95d34:	vpandq -0x384f6d6(%rip){1to8},%zmm0,%zmm0        # 446668 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d3e:	vpandq -0x384f6d0(%rip){1to8},%zmm6,%zmm4        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d48:	movzbl %r13b,%eax
 3c95d4c:	vptestmq -0x384f6f6(%rip){1to8},%zmm6,%k2{%k1}        # 446660 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d56:	mov    0x30(%rdi),%r8
 3c95d5a:	tzcnt  %eax,%eax
 3c95d5e:	vpbroadcastq %rax,%zmm3
 3c95d64:	vpermq %zmm0,%zmm3,%zmm3
 3c95d6a:	vpaddq %zmm2,%zmm4,%zmm1
 3c95d70:	vmovq  %xmm3,%rax
 3c95d75:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c95d7b:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d81:	lea    (%rax,%rax,4),%rax
 3c95d85:	shl    $0x4,%rax
 3c95d89:	vpcmpleuq 0x10(%r8,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d92:	kmovd  %k0,%r14d
 3c95d96:	knotb  %k1,%k0
 3c95d9a:	kmovd  %k0,%eax
 3c95d9e:	and    %r13b,%al
 3c95da1:	jne    3c9608e <foreign_debug_check_mixed_batch+0x4ce>
 3c95da7:	xor    %eax,%eax
 3c95da9:	cmp    %r13b,%r14b
 3c95dac:	jne    3c95e3e <foreign_debug_check_mixed_batch+0x27e>
 3c95db2:	and    %r12b,%r13b
 3c95db5:	je     3c95dc0 <foreign_debug_check_mixed_batch+0x200>
 3c95db7:	jmp    3c95e3e <foreign_debug_check_mixed_batch+0x27e>
 3c95dbc:	test   %al,%al
 3c95dbe:	je     3c95e3c <foreign_debug_check_mixed_batch+0x27c>
 3c95dc0:	vpcmpeqq -0x384f7b2(%rip){1to8},%zmm9,%k1{%k6}        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95dca:	vpcmpeqq -0x384f794(%rip){1to8},%zmm9,%k0{%k5}        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95dd4:	kmovd  %k1,%edi
 3c95dd8:	kmovd  %k0,%eax
 3c95ddc:	and    %dil,%r12b
 3c95ddf:	or     %al,%r12b
 3c95de2:	jne    3c95e3c <foreign_debug_check_mixed_batch+0x27c>
 3c95de4:	vpandq -0x384f79e(%rip){1to8},%zmm6,%zmm0        # 446650 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95dee:	vptestmq -0x384f7c0(%rip){1to8},%zmm8,%k2{%k3}        # 446638 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95df8:	not    %r15b
 3c95dfb:	kmovd  %k4,%eax
 3c95dff:	kmovd  %r15d,%k3
 3c95e04:	or     %dil,%r15b
 3c95e07:	mov    %eax,%edi
 3c95e09:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c95e0f:	not    %dil
 3c95e12:	and    %bpl,%dil
 3c95e15:	and    %r15b,%dil
 3c95e18:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c95e1e:	vpaddq -0x384f7b8(%rip){1to8},%zmm1,%zmm1{%k2}        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e28:	vpcmpnleuq -0x384f7bb(%rip){1to8},%zmm1,%k0        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e33:	kmovd  %k0,%r8d
 3c95e37:	test   %dil,%r8b
 3c95e3a:	je     3c95e53 <foreign_debug_check_mixed_batch+0x293>
 3c95e3c:	xor    %eax,%eax
 3c95e3e:	add    $0x1b8,%rsp
 3c95e45:	pop    %rbx
 3c95e46:	pop    %r12
 3c95e48:	pop    %r13
 3c95e4a:	pop    %r14
 3c95e4c:	pop    %r15
 3c95e4e:	pop    %rbp
 3c95e4f:	vzeroupper
 3c95e52:	ret
 3c95e53:	vpaddq %zmm5,%zmm7,%zmm1
 3c95e59:	test   %r9b,%r9b
 3c95e5c:	jne    3c96077 <foreign_debug_check_mixed_batch+0x4b7>
 3c95e62:	vmovdqa64 -0x385796c(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e6c:	dec    %edx
 3c95e6e:	shr    $1,%bl
 3c95e70:	mov    (%rsi),%r8
 3c95e73:	lea    (%rdx,%rdx,2),%r9
 3c95e77:	mov    (%rsi,%r9,8),%rsi
 3c95e7b:	vpermq %zmm5,%zmm0,%zmm0
 3c95e81:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e88:	kmovd  %k0,%edi
 3c95e8c:	and    %bl,%dil
 3c95e8f:	cmpq   $0xffffffffffffffff,(%rcx)
 3c95e93:	jne    3c95e98 <foreign_debug_check_mixed_batch+0x2d8>
 3c95e95:	mov    %r8,(%rcx)
 3c95e98:	movzbl %al,%eax
 3c95e9b:	xor    %r9d,%r9d
 3c95e9e:	bt     %edx,%eax
 3c95ea1:	setb   %r9b
 3c95ea5:	lea    0x4(%rsi,%r9,4),%rax
 3c95eaa:	mov    0x8(%rcx),%r9
 3c95eae:	mov    $0xffffffffffffffff,%rsi
 3c95eb5:	cmp    %r9,%r8
 3c95eb8:	cmovb  %rsi,%rax
 3c95ebc:	cmp    %dil,%bl
 3c95ebf:	cmovne %rsi,%rax
 3c95ec3:	cmp    $0xffffffffffffffff,%r9
 3c95ec7:	cmove  %r9,%rax
 3c95ecb:	mov    %rax,0x8(%rcx)
 3c95ecf:	mov    $0x1,%al
 3c95ed1:	jmp    3c95e3e <foreign_debug_check_mixed_batch+0x27e>
 3c95ed6:	mov    0x20(%rdi),%rax
 3c95eda:	cmp    $0xff,%r15b
 3c95ede:	je     3c95eeb <foreign_debug_check_mixed_batch+0x32b>
 3c95ee0:	test   $0x1,%r15b
 3c95ee4:	jne    3c95f5d <foreign_debug_check_mixed_batch+0x39d>
 3c95ee6:	xor    %r10d,%r10d
 3c95ee9:	jmp    3c95f65 <foreign_debug_check_mixed_batch+0x3a5>
 3c95eeb:	mov    $0x410,%r8w
 3c95ef0:	vmovdqa -0x384e2d8(%rip),%ymm4        # 447c20 <foreign_order_sort.masks8+0x1300>
 3c95ef8:	vmovdqa -0x384e300(%rip),%ymm0        # 447c00 <foreign_order_sort.masks8+0x12e0>
 3c95f00:	kmovd  %r8d,%k1
 3c95f05:	mov    $0x4104,%r8w
 3c95f0a:	vmovdqu32 0x8c(%rsi),%zmm1{%k1}{z}
 3c95f14:	kmovd  %r8d,%k1
 3c95f19:	mov    $0x1041,%r8w
 3c95f1e:	vmovdqu32 0x4c(%rsi),%zmm6{%k1}{z}
 3c95f28:	kmovd  %r8d,%k1
 3c95f2d:	vmovdqu32 0xc(%rsi),%zmm3{%k1}{z}
 3c95f37:	kxnorb %k0,%k0,%k1
 3c95f3b:	vpermi2d %zmm6,%zmm3,%zmm4
 3c95f41:	vpxor  %xmm6,%xmm6,%xmm6
 3c95f45:	vpermt2d %zmm1,%zmm0,%zmm4
 3c95f4b:	vpmovzxdq %ymm4,%zmm0
 3c95f51:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c95f58:	jmp    3c96070 <foreign_debug_check_mixed_batch+0x4b0>
 3c95f5d:	mov    0xc(%rsi),%r8d
 3c95f61:	mov    (%rax,%r8,8),%r10
 3c95f65:	test   $0x2,%r15b
 3c95f69:	jne    3c95f70 <foreign_debug_check_mixed_batch+0x3b0>
 3c95f6b:	xor    %r11d,%r11d
 3c95f6e:	jmp    3c95f78 <foreign_debug_check_mixed_batch+0x3b8>
 3c95f70:	mov    0x24(%rsi),%r8d
 3c95f74:	mov    (%rax,%r8,8),%r11
 3c95f78:	test   $0x4,%r15b
 3c95f7c:	jne    3c95f83 <foreign_debug_check_mixed_batch+0x3c3>
 3c95f7e:	xor    %r13d,%r13d
 3c95f81:	jmp    3c95f8b <foreign_debug_check_mixed_batch+0x3cb>
 3c95f83:	mov    0x3c(%rsi),%r8d
 3c95f87:	mov    (%rax,%r8,8),%r13
 3c95f8b:	test   $0x8,%r15b
 3c95f8f:	jne    3c95f9c <foreign_debug_check_mixed_batch+0x3dc>
 3c95f91:	movq   $0x0,0x18(%rsp)
 3c95f9a:	jmp    3c95fa9 <foreign_debug_check_mixed_batch+0x3e9>
 3c95f9c:	mov    0x54(%rsi),%r8d
 3c95fa0:	mov    (%rax,%r8,8),%r8
 3c95fa4:	mov    %r8,0x18(%rsp)
 3c95fa9:	test   $0x10,%r15b
 3c95fad:	jne    3c95fba <foreign_debug_check_mixed_batch+0x3fa>
 3c95faf:	movq   $0x0,0x10(%rsp)
 3c95fb8:	jmp    3c95fc7 <foreign_debug_check_mixed_batch+0x407>
 3c95fba:	mov    0x6c(%rsi),%r8d
 3c95fbe:	mov    (%rax,%r8,8),%r8
 3c95fc2:	mov    %r8,0x10(%rsp)
 3c95fc7:	test   $0x20,%r15b
 3c95fcb:	jne    3c95fd2 <foreign_debug_check_mixed_batch+0x412>
 3c95fcd:	xor    %r8d,%r8d
 3c95fd0:	jmp    3c95fdd <foreign_debug_check_mixed_batch+0x41d>
 3c95fd2:	mov    0x84(%rsi),%r8d
 3c95fd9:	mov    (%rax,%r8,8),%r8
 3c95fdd:	test   $0x40,%r15b
 3c95fe1:	jne    3c95fe8 <foreign_debug_check_mixed_batch+0x428>
 3c95fe3:	xor    %r14d,%r14d
 3c95fe6:	jmp    3c95ff3 <foreign_debug_check_mixed_batch+0x433>
 3c95fe8:	mov    0x9c(%rsi),%r14d
 3c95fef:	mov    (%rax,%r14,8),%r14
 3c95ff3:	test   %r15b,%r15b
 3c95ff6:	js     3c95ffc <foreign_debug_check_mixed_batch+0x43c>
 3c95ff8:	xor    %eax,%eax
 3c95ffa:	jmp    3c96023 <foreign_debug_check_mixed_batch+0x463>
 3c95ffc:	mov    %r13,0x20(%rsp)
 3c96001:	mov    %r11,%r13
 3c96004:	mov    %r10,%r11
 3c96007:	mov    %r9d,%r10d
 3c9600a:	mov    0xb4(%rsi),%r9d
 3c96011:	mov    (%rax,%r9,8),%rax
 3c96015:	mov    %r10d,%r9d
 3c96018:	mov    %r11,%r10
 3c9601b:	mov    %r13,%r11
 3c9601e:	mov    0x20(%rsp),%r13
 3c96023:	vmovq  0x10(%rsp),%xmm3
 3c96029:	vmovq  %rax,%xmm0
 3c9602e:	vmovq  %r14,%xmm1
 3c96033:	vmovq  %r11,%xmm4
 3c96038:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c9603c:	vmovq  %r8,%xmm1
 3c96041:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96045:	vmovq  %r13,%xmm3
 3c9604a:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c96050:	vmovq  0x18(%rsp),%xmm1
 3c96056:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c9605a:	vmovq  %r10,%xmm3
 3c9605f:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c96063:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c96069:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c96070:	mov    $0x1,%al
 3c96072:	jmp    3c95cfc <foreign_debug_check_mixed_batch+0x13c>
 3c96077:	movzbl %bpl,%esi
 3c9607b:	mov    %rcx,%rdi
 3c9607e:	vmovdqa64 %zmm5,%zmm0
 3c96084:	call   3c961e8 <foreign_debug_checked_fields>
 3c96089:	jmp    3c95ecf <foreign_debug_check_mixed_batch+0x30f>
 3c9608e:	movzbl %al,%eax
 3c96091:	mov    %rsi,0x18(%rsp)
 3c96096:	mov    %rcx,0x10(%rsp)
 3c9609b:	mov    %rdx,0x20(%rsp)
 3c960a0:	vmovdqu64 %zmm5,0x170(%rsp)
 3c960ab:	vmovdqu64 %zmm2,0x130(%rsp)
 3c960b6:	mov    %r9d,0x2c(%rsp)
 3c960bb:	vmovdqu64 %zmm7,0xf0(%rsp)
 3c960c6:	vmovdqu64 %zmm8,0xb0(%rsp)
 3c960d1:	kmovw  %k3,0xe(%rsp)
 3c960d7:	kmovw  %k4,0xc(%rsp)
 3c960dd:	kmovw  %k5,0xa(%rsp)
 3c960e3:	vmovdqu64 %zmm6,0x70(%rsp)
 3c960ee:	vmovdqu64 %zmm9,0x30(%rsp)
 3c960f9:	kmovw  %k6,0x8(%rsp)
 3c960ff:	mov    %eax,%esi
 3c96101:	call   3c9618a <foreign_debug_strings_further>
 3c96106:	vmovdqu64 0x30(%rsp),%zmm9
 3c96111:	vmovdqu64 0x70(%rsp),%zmm6
 3c9611c:	vmovdqu64 0xb0(%rsp),%zmm8
 3c96127:	vmovdqu64 0xf0(%rsp),%zmm7
 3c96132:	vmovdqu64 0x130(%rsp),%zmm2
 3c9613d:	vmovdqu64 0x170(%rsp),%zmm5
 3c96148:	kmovw  0x8(%rsp),%k6
 3c9614e:	kmovw  0xa(%rsp),%k5
 3c96154:	kmovw  0xc(%rsp),%k4
 3c9615a:	kmovw  0xe(%rsp),%k3
 3c96160:	mov    0x2c(%rsp),%r9d
 3c96165:	mov    0x18(%rsp),%rsi
 3c9616a:	mov    0x20(%rsp),%rdx
 3c9616f:	mov    0x10(%rsp),%rcx
 3c96174:	or     %r14b,%al
 3c96177:	mov    %eax,%r14d
 3c9617a:	xor    %eax,%eax
 3c9617c:	cmp    %r13b,%r14b
 3c9617f:	je     3c95db2 <foreign_debug_check_mixed_batch+0x1f2>
 3c96185:	jmp    3c95e3e <foreign_debug_check_mixed_batch+0x27e>
