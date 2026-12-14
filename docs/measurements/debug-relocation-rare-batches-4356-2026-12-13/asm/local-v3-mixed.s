0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x1f8,%rsp
 3c95ba1:	vpandq -0x384f533(%rip){1to8},%zmm1,%zmm3        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95bab:	vpbroadcastq -0x384f59d(%rip),%zmm4        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bb5:	mov    $0xff,%eax
 3c95bba:	vpbroadcastq -0x384f584(%rip),%zmm7        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bc4:	vmovdqa64 %zmm0,%zmm5
 3c95bca:	vpxor  %xmm0,%xmm0,%xmm0
 3c95bce:	vmovdqu %ymm0,0x10(%rdi)
 3c95bd3:	vmovdqu %ymm0,(%rdi)
 3c95bd7:	vpsrlq $0x20,%zmm1,%zmm0
 3c95bde:	mov    %rdi,%rbx
 3c95be1:	vpxor  %xmm6,%xmm6,%xmm6
 3c95be5:	bzhi   %r8d,%eax,%ebp
 3c95bea:	kmovd  %ebp,%k3
 3c95bee:	vptestmq %zmm0,%zmm0,%k5{%k3}
 3c95bf4:	vpsllvq %zmm3,%zmm4,%zmm8
 3c95bfa:	kmovd  %k5,%r12d
 3c95bfe:	vptestmq -0x384f5e8(%rip){1to8},%zmm8,%k0{%k3}        # 446620 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95c08:	vptestmq -0x384f5ea(%rip){1to8},%zmm8,%k4{%k3}        # 446628 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c12:	vpsllq $0x3f,%zmm8,%zmm1
 3c95c19:	kmovd  %k0,%eax
 3c95c1d:	vpmovq2m %zmm1,%k0
 3c95c23:	vpbroadcastq -0x384f5e5(%rip),%zmm7{%k4}        # 446648 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c2d:	kandb  %k3,%k0,%k1
 3c95c31:	kmovd  %k1,%r11d
 3c95c35:	vptestmq -0x384f60f(%rip){1to8},%zmm8,%k1{%k3}        # 446630 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c3f:	mov    %r11d,%r15d
 3c95c42:	not    %r15b
 3c95c45:	and    %bpl,%r15b
 3c95c48:	kmovd  %k1,%r10d
 3c95c4c:	cmp    %bpl,%al
 3c95c4f:	jne    3c95cdc <foreign_debug_check_mixed_batch+0x14c>
 3c95c55:	vpbroadcastq 0x10(%rsi),%zmm1
 3c95c5c:	vpsubq %zmm5,%zmm1,%zmm3
 3c95c62:	vpcmpnltuq %zmm5,%zmm1,%k1
 3c95c69:	vpcmpleuq %zmm3,%zmm7,%k1{%k1}
 3c95c70:	korb   %k0,%k1,%k0
 3c95c74:	kandb  %k3,%k0,%k0
 3c95c78:	kmovd  %k0,%eax
 3c95c7c:	cmp    %bpl,%al
 3c95c7f:	jne    3c95cdc <foreign_debug_check_mixed_batch+0x14c>
 3c95c81:	mov    (%rsi),%rax
 3c95c84:	mov    0x80(%rax),%eax
 3c95c8a:	vpbroadcastq %rax,%zmm1
 3c95c90:	vpcmpgtq %zmm0,%zmm1,%k0{%k3}
 3c95c96:	kmovd  %k0,%eax
 3c95c9a:	cmp    %bpl,%al
 3c95c9d:	sete   %al
 3c95ca0:	jne    3c95cde <foreign_debug_check_mixed_batch+0x14e>
 3c95ca2:	test   %r12b,%r12b
 3c95ca5:	je     3c95cde <foreign_debug_check_mixed_batch+0x14e>
 3c95ca7:	cmp    $0xff,%r12b
 3c95cab:	jne    3c95ee4 <foreign_debug_check_mixed_batch+0x354>
 3c95cb1:	vpbroadcastq %xmm0,%zmm1
 3c95cb7:	vpcmpneqq %zmm1,%zmm0,%k0
 3c95cbe:	kmovd  %k0,%eax
 3c95cc2:	test   %al,%al
 3c95cc4:	jne    3c95ee4 <foreign_debug_check_mixed_batch+0x354>
 3c95cca:	mov    0xc(%rdx),%eax
 3c95ccd:	mov    0x20(%rsi),%rdi
 3c95cd1:	vpbroadcastq (%rdi,%rax,8),%zmm6
 3c95cd8:	mov    $0x1,%al
 3c95cda:	jmp    3c95cde <foreign_debug_check_mixed_batch+0x14e>
 3c95cdc:	xor    %eax,%eax
 3c95cde:	mov    %r15d,%edi
 3c95ce1:	vpsrlq $0x3d,%zmm6,%zmm9
 3c95ce8:	and    %r12b,%dil
 3c95ceb:	kmovd  %edi,%k6
 3c95cef:	test   %al,%al
 3c95cf1:	je     3c95d9b <foreign_debug_check_mixed_batch+0x20b>
 3c95cf7:	vpcmpeqq -0x384f6a9(%rip){1to8},%zmm9,%k1{%k6}        # 446658 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95d01:	kmovd  %k1,%r14d
 3c95d05:	test   %r14b,%r14b
 3c95d08:	je     3c95d9b <foreign_debug_check_mixed_batch+0x20b>
 3c95d0e:	vpsrlq $0x20,%zmm6,%zmm0
 3c95d15:	vpandq -0x384f6b7(%rip){1to8},%zmm0,%zmm0        # 446668 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d1f:	vpandq -0x384f6b1(%rip){1to8},%zmm6,%zmm4        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d29:	movzbl %r14b,%eax
 3c95d2d:	vptestmq -0x384f6d7(%rip){1to8},%zmm6,%k2{%k1}        # 446660 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d37:	mov    0x30(%rsi),%rdi
 3c95d3b:	tzcnt  %eax,%eax
 3c95d3f:	vpbroadcastq %rax,%zmm3
 3c95d45:	vpermq %zmm0,%zmm3,%zmm3
 3c95d4b:	vpaddq %zmm2,%zmm4,%zmm1
 3c95d51:	vmovq  %xmm3,%rax
 3c95d56:	vmovdqa64 %zmm4,%zmm1{%k2}
 3c95d5c:	vpcmpeqq %zmm3,%zmm0,%k1{%k1}
 3c95d62:	lea    (%rax,%rax,4),%rax
 3c95d66:	shl    $0x4,%rax
 3c95d6a:	vpcmpleuq 0x10(%rdi,%rax,1){1to8},%zmm1,%k0{%k1}
 3c95d73:	kmovd  %k0,%r13d
 3c95d77:	knotb  %k1,%k0
 3c95d7b:	kmovd  %k0,%eax
 3c95d7f:	and    %r14b,%al
 3c95d82:	jne    3c960b8 <foreign_debug_check_mixed_batch+0x528>
 3c95d88:	cmp    %r14b,%r13b
 3c95d8b:	jne    3c95e1b <foreign_debug_check_mixed_batch+0x28b>
 3c95d91:	and    %r10b,%r14b
 3c95d94:	je     3c95d9f <foreign_debug_check_mixed_batch+0x20f>
 3c95d96:	jmp    3c95e1b <foreign_debug_check_mixed_batch+0x28b>
 3c95d9b:	test   %al,%al
 3c95d9d:	je     3c95e1b <foreign_debug_check_mixed_batch+0x28b>
 3c95d9f:	vpcmpeqq -0x384f791(%rip){1to8},%zmm9,%k1{%k6}        # 446618 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95da9:	vpcmpeqq -0x384f773(%rip){1to8},%zmm9,%k0{%k5}        # 446640 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95db3:	kmovd  %k1,%edi
 3c95db7:	kmovd  %k0,%eax
 3c95dbb:	and    %dil,%r10b
 3c95dbe:	or     %al,%r10b
 3c95dc1:	jne    3c95e1b <foreign_debug_check_mixed_batch+0x28b>
 3c95dc3:	vpandq -0x384f77d(%rip){1to8},%zmm6,%zmm0        # 446650 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95dcd:	vptestmq -0x384f79f(%rip){1to8},%zmm8,%k2{%k3}        # 446638 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95dd7:	not    %r12b
 3c95dda:	kmovd  %k4,%eax
 3c95dde:	kmovd  %r12d,%k3
 3c95de3:	or     %dil,%r12b
 3c95de6:	mov    %eax,%edi
 3c95de8:	vmovdqa64 %zmm2,%zmm1{%k3}{z}
 3c95dee:	not    %dil
 3c95df1:	and    %r15b,%dil
 3c95df4:	and    %r12b,%dil
 3c95df7:	vpaddq %zmm2,%zmm0,%zmm1{%k1}
 3c95dfd:	vpaddq -0x384f797(%rip){1to8},%zmm1,%zmm1{%k2}        # 446670 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95e07:	vpcmpnleuq -0x384f79a(%rip){1to8},%zmm1,%k0        # 446678 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95e12:	kmovd  %k0,%r10d
 3c95e16:	test   %dil,%r10b
 3c95e19:	je     3c95e61 <foreign_debug_check_mixed_batch+0x2d1>
 3c95e1b:	mov    %r8d,%eax
 3c95e1e:	add    %rcx,%rax
 3c95e21:	lea    0x40(%rsp),%rdi
 3c95e26:	mov    %rcx,%rdx
 3c95e29:	mov    %r9,%r8
 3c95e2c:	mov    %rax,%rcx
 3c95e2f:	vzeroupper
 3c95e32:	call   3c951e0 <foreign_debug_check>
 3c95e37:	vmovdqu 0x50(%rsp),%ymm1
 3c95e3d:	vmovdqu 0x40(%rsp),%ymm0
 3c95e43:	vmovdqu %ymm1,0x10(%rbx)
 3c95e48:	vmovdqu %ymm0,(%rbx)
 3c95e4c:	add    $0x1f8,%rsp
 3c95e53:	pop    %rbx
 3c95e54:	pop    %r12
 3c95e56:	pop    %r13
 3c95e58:	pop    %r14
 3c95e5a:	pop    %r15
 3c95e5c:	pop    %rbp
 3c95e5d:	vzeroupper
 3c95e60:	ret
 3c95e61:	vpaddq %zmm5,%zmm7,%zmm1
 3c95e67:	test   %r11b,%r11b
 3c95e6a:	jne    3c96095 <foreign_debug_check_mixed_batch+0x505>
 3c95e70:	vmovdqa64 -0x385797a(%rip),%zmm0        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95e7a:	dec    %r8d
 3c95e7d:	shr    $1,%bpl
 3c95e80:	mov    (%rdx),%rsi
 3c95e83:	lea    (%r8,%r8,2),%rdi
 3c95e87:	mov    (%rdx,%rdi,8),%rdx
 3c95e8b:	vpermq %zmm5,%zmm0,%zmm0
 3c95e91:	vpcmpleuq %zmm0,%zmm1,%k0
 3c95e98:	kmovd  %k0,%ecx
 3c95e9c:	and    %bpl,%cl
 3c95e9f:	cmpq   $0xffffffffffffffff,(%r9)
 3c95ea3:	jne    3c95ea8 <foreign_debug_check_mixed_batch+0x318>
 3c95ea5:	mov    %rsi,(%r9)
 3c95ea8:	movzbl %al,%eax
 3c95eab:	xor    %edi,%edi
 3c95ead:	bt     %r8d,%eax
 3c95eb1:	mov    0x8(%r9),%r8
 3c95eb5:	setb   %dil
 3c95eb9:	lea    0x4(%rdx,%rdi,4),%rax
 3c95ebe:	mov    $0xffffffffffffffff,%rdi
 3c95ec5:	cmp    %r8,%rsi
 3c95ec8:	cmovb  %rdi,%rax
 3c95ecc:	cmp    %cl,%bpl
 3c95ecf:	cmovne %rdi,%rax
 3c95ed3:	cmp    $0xffffffffffffffff,%r8
 3c95ed7:	cmove  %r8,%rax
 3c95edb:	mov    %rax,0x8(%r9)
 3c95edf:	jmp    3c95e4c <foreign_debug_check_mixed_batch+0x2bc>
 3c95ee4:	mov    0x20(%rsi),%rax
 3c95ee8:	cmp    $0xff,%r12b
 3c95eec:	je     3c95eff <foreign_debug_check_mixed_batch+0x36f>
 3c95eee:	test   $0x1,%r12b
 3c95ef2:	jne    3c95f6d <foreign_debug_check_mixed_batch+0x3dd>
 3c95ef4:	movq   $0x0,0x20(%rsp)
 3c95efd:	jmp    3c95f79 <foreign_debug_check_mixed_batch+0x3e9>
 3c95eff:	mov    $0x410,%di
 3c95f03:	vmovdqa -0x384e2eb(%rip),%ymm4        # 447c20 <foreign_order_sort.masks8+0x1300>
 3c95f0b:	vmovdqa -0x384e313(%rip),%ymm0        # 447c00 <foreign_order_sort.masks8+0x12e0>
 3c95f13:	kmovd  %edi,%k1
 3c95f17:	mov    $0x4104,%di
 3c95f1b:	vmovdqu32 0x8c(%rdx),%zmm1{%k1}{z}
 3c95f25:	kmovd  %edi,%k1
 3c95f29:	mov    $0x1041,%di
 3c95f2d:	vmovdqu32 0x4c(%rdx),%zmm6{%k1}{z}
 3c95f37:	kmovd  %edi,%k1
 3c95f3b:	vmovdqu32 0xc(%rdx),%zmm3{%k1}{z}
 3c95f45:	kxnorb %k0,%k0,%k1
 3c95f49:	vpermi2d %zmm6,%zmm3,%zmm4
 3c95f4f:	vpxor  %xmm6,%xmm6,%xmm6
 3c95f53:	vpermt2d %zmm1,%zmm0,%zmm4
 3c95f59:	vpmovzxdq %ymm4,%zmm0
 3c95f5f:	vpgatherqq (%rax,%zmm0,8),%zmm6{%k1}
 3c95f66:	mov    $0x1,%al
 3c95f68:	jmp    3c95cde <foreign_debug_check_mixed_batch+0x14e>
 3c95f6d:	mov    0xc(%rdx),%edi
 3c95f70:	mov    (%rax,%rdi,8),%rdi
 3c95f74:	mov    %rdi,0x20(%rsp)
 3c95f79:	test   $0x2,%r12b
 3c95f7d:	jne    3c95f8a <foreign_debug_check_mixed_batch+0x3fa>
 3c95f7f:	movq   $0x0,0x18(%rsp)
 3c95f88:	jmp    3c95f96 <foreign_debug_check_mixed_batch+0x406>
 3c95f8a:	mov    0x24(%rdx),%edi
 3c95f8d:	mov    (%rax,%rdi,8),%rdi
 3c95f91:	mov    %rdi,0x18(%rsp)
 3c95f96:	test   $0x4,%r12b
 3c95f9a:	jne    3c95fa0 <foreign_debug_check_mixed_batch+0x410>
 3c95f9c:	xor    %edi,%edi
 3c95f9e:	jmp    3c95fa7 <foreign_debug_check_mixed_batch+0x417>
 3c95fa0:	mov    0x3c(%rdx),%edi
 3c95fa3:	mov    (%rax,%rdi,8),%rdi
 3c95fa7:	test   $0x8,%r12b
 3c95fab:	jne    3c95fb2 <foreign_debug_check_mixed_batch+0x422>
 3c95fad:	xor    %r14d,%r14d
 3c95fb0:	jmp    3c95fc2 <foreign_debug_check_mixed_batch+0x432>
 3c95fb2:	mov    %rdi,%r14
 3c95fb5:	mov    0x54(%rdx),%edi
 3c95fb8:	mov    (%rax,%rdi,8),%r13
 3c95fbc:	mov    %r14,%rdi
 3c95fbf:	mov    %r13,%r14
 3c95fc2:	mov    %r10d,0x4(%rsp)
 3c95fc7:	test   $0x10,%r12b
 3c95fcb:	jne    3c95fd8 <foreign_debug_check_mixed_batch+0x448>
 3c95fcd:	movq   $0x0,0x10(%rsp)
 3c95fd6:	jmp    3c95fe5 <foreign_debug_check_mixed_batch+0x455>
 3c95fd8:	mov    0x6c(%rdx),%r10d
 3c95fdc:	mov    (%rax,%r10,8),%r10
 3c95fe0:	mov    %r10,0x10(%rsp)
 3c95fe5:	test   $0x20,%r12b
 3c95fe9:	jne    3c95ff0 <foreign_debug_check_mixed_batch+0x460>
 3c95feb:	xor    %r10d,%r10d
 3c95fee:	jmp    3c95ffb <foreign_debug_check_mixed_batch+0x46b>
 3c95ff0:	mov    0x84(%rdx),%r10d
 3c95ff7:	mov    (%rax,%r10,8),%r10
 3c95ffb:	test   $0x40,%r12b
 3c95fff:	jne    3c96006 <foreign_debug_check_mixed_batch+0x476>
 3c96001:	xor    %r13d,%r13d
 3c96004:	jmp    3c96011 <foreign_debug_check_mixed_batch+0x481>
 3c96006:	mov    0x9c(%rdx),%r13d
 3c9600d:	mov    (%rax,%r13,8),%r13
 3c96011:	test   %r12b,%r12b
 3c96014:	js     3c9601a <foreign_debug_check_mixed_batch+0x48a>
 3c96016:	xor    %eax,%eax
 3c96018:	jmp    3c9603b <foreign_debug_check_mixed_batch+0x4ab>
 3c9601a:	mov    %r14,0x28(%rsp)
 3c9601f:	mov    %rdi,%r14
 3c96022:	mov    %r11d,%edi
 3c96025:	mov    0xb4(%rdx),%r11d
 3c9602c:	mov    (%rax,%r11,8),%rax
 3c96030:	mov    %edi,%r11d
 3c96033:	mov    %r14,%rdi
 3c96036:	mov    0x28(%rsp),%r14
 3c9603b:	vmovq  0x10(%rsp),%xmm3
 3c96041:	vmovq  %rax,%xmm0
 3c96046:	vmovq  %r13,%xmm1
 3c9604b:	vmovq  0x18(%rsp),%xmm4
 3c96051:	mov    $0x1,%al
 3c96053:	vpunpcklqdq %xmm0,%xmm1,%xmm0
 3c96057:	vmovq  %r10,%xmm1
 3c9605c:	mov    0x4(%rsp),%r10d
 3c96061:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96065:	vmovq  %rdi,%xmm3
 3c9606a:	vinserti128 $0x1,%xmm0,%ymm1,%ymm0
 3c96070:	vmovq  %r14,%xmm1
 3c96075:	vpunpcklqdq %xmm1,%xmm3,%xmm1
 3c96079:	vmovq  0x20(%rsp),%xmm3
 3c9607f:	vpunpcklqdq %xmm4,%xmm3,%xmm3
 3c96083:	vinserti128 $0x1,%xmm1,%ymm3,%ymm1
 3c96089:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm6
 3c96090:	jmp    3c95cde <foreign_debug_check_mixed_batch+0x14e>
 3c96095:	movzbl %r15b,%esi
 3c96099:	mov    %r9,%rdi
 3c9609c:	vmovdqa64 %zmm5,%zmm0
 3c960a2:	add    $0x1f8,%rsp
 3c960a9:	pop    %rbx
 3c960aa:	pop    %r12
 3c960ac:	pop    %r13
 3c960ae:	pop    %r14
 3c960b0:	pop    %r15
 3c960b2:	pop    %rbp
 3c960b3:	jmp    3c96231 <foreign_debug_checked_fields>
 3c960b8:	movzbl %al,%eax
 3c960bb:	mov    %rsi,0x20(%rsp)
 3c960c0:	mov    %rsi,%rdi
 3c960c3:	mov    %r9,0x18(%rsp)
 3c960c8:	mov    %r8,0x28(%rsp)
 3c960cd:	mov    %rdx,0x10(%rsp)
 3c960d2:	mov    %rcx,0x38(%rsp)
 3c960d7:	vmovdqu64 %zmm5,0x1b0(%rsp)
 3c960e2:	vmovdqu64 %zmm2,0x170(%rsp)
 3c960ed:	mov    %r11d,0x34(%rsp)
 3c960f2:	vmovdqu64 %zmm7,0x130(%rsp)
 3c960fd:	vmovdqu64 %zmm8,0xf0(%rsp)
 3c96108:	kmovw  %k3,0xe(%rsp)
 3c9610e:	kmovw  %k4,0xc(%rsp)
 3c96114:	mov    %r10d,0x4(%rsp)
 3c96119:	kmovw  %k5,0xa(%rsp)
 3c9611f:	vmovdqu64 %zmm6,0xb0(%rsp)
 3c9612a:	vmovdqu64 %zmm9,0x70(%rsp)
 3c96135:	kmovw  %k6,0x8(%rsp)
 3c9613b:	mov    %eax,%esi
 3c9613d:	call   3c961d3 <foreign_debug_strings_further>
 3c96142:	vmovdqu64 0x70(%rsp),%zmm9
 3c9614d:	vmovdqu64 0xb0(%rsp),%zmm6
 3c96158:	vmovdqu64 0xf0(%rsp),%zmm8
 3c96163:	vmovdqu64 0x130(%rsp),%zmm7
 3c9616e:	vmovdqu64 0x170(%rsp),%zmm2
 3c96179:	vmovdqu64 0x1b0(%rsp),%zmm5
 3c96184:	kmovw  0x8(%rsp),%k6
 3c9618a:	kmovw  0xa(%rsp),%k5
 3c96190:	mov    0x4(%rsp),%r10d
 3c96195:	kmovw  0xc(%rsp),%k4
 3c9619b:	kmovw  0xe(%rsp),%k3
 3c961a1:	mov    0x34(%rsp),%r11d
 3c961a6:	mov    0x20(%rsp),%rsi
 3c961ab:	mov    0x38(%rsp),%rcx
 3c961b0:	mov    0x10(%rsp),%rdx
 3c961b5:	mov    0x28(%rsp),%r8
 3c961ba:	mov    0x18(%rsp),%r9
 3c961bf:	or     %r13b,%al
 3c961c2:	mov    %eax,%r13d
 3c961c5:	cmp    %r14b,%r13b
 3c961c8:	je     3c95d91 <foreign_debug_check_mixed_batch+0x201>
 3c961ce:	jmp    3c95e1b <foreign_debug_check_mixed_batch+0x28b>
