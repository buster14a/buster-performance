0000000003c95b90 <foreign_debug_check_mixed_batch>:
 3c95b90:	push   %rbp
 3c95b91:	push   %r15
 3c95b93:	push   %r14
 3c95b95:	push   %r13
 3c95b97:	push   %r12
 3c95b99:	push   %rbx
 3c95b9a:	sub    $0x48,%rsp
 3c95b9e:	vpandq -0x384f570(%rip){1to8},%zmm1,%zmm6        # 446638 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95ba8:	vpsrlq $0x20,%zmm1,%zmm5
 3c95baf:	vpbroadcastq -0x384f5e1(%rip),%zmm1        # 4465d8 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95bb9:	mov    $0xff,%eax
 3c95bbe:	vxorps %xmm3,%xmm3,%xmm3
 3c95bc2:	vmovups %ymm3,0x10(%rdi)
 3c95bc7:	vmovups %ymm3,(%rdi)
 3c95bcb:	mov    %rdi,%rbx
 3c95bce:	vpxor  %xmm4,%xmm4,%xmm4
 3c95bd2:	bzhi   %r8d,%eax,%eax
 3c95bd7:	kmovd  %eax,%k1
 3c95bdb:	vptestmq %zmm5,%zmm5,%k3{%k1}
 3c95be1:	vpsllvq %zmm6,%zmm1,%zmm3
 3c95be7:	vpbroadcastq -0x384f5f1(%rip),%zmm1        # 446600 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95bf1:	kmovd  %k3,%edi
 3c95bf5:	vptestmq -0x384f61f(%rip){1to8},%zmm3,%k0{%k1}        # 4465e0 <foreign_debug_test_merge.lane_counts+0x1080>
 3c95bff:	vptestmq -0x384f621(%rip){1to8},%zmm3,%k2{%k1}        # 4465e8 <foreign_debug_test_merge.lane_counts+0x1088>
 3c95c09:	kmovd  %k0,%r11d
 3c95c0d:	vptestmq -0x384f627(%rip){1to8},%zmm3,%k0{%k1}        # 4465f0 <foreign_debug_test_merge.lane_counts+0x1090>
 3c95c17:	vpbroadcastq -0x384f619(%rip),%zmm1{%k2}        # 446608 <foreign_debug_test_merge.lane_counts+0x10a8>
 3c95c21:	kmovd  %k0,%r10d
 3c95c25:	cmp    %al,%r11b
 3c95c28:	jne    3c95cb6 <foreign_debug_check_mixed_batch+0x126>
 3c95c2e:	vpbroadcastq 0x10(%rsi),%zmm6
 3c95c35:	vpsubq %zmm0,%zmm6,%zmm7
 3c95c3b:	vpcmpnltuq %zmm0,%zmm6,%k4
 3c95c42:	vpcmpleuq %zmm7,%zmm1,%k0{%k4}
 3c95c49:	kandb  %k1,%k0,%k0
 3c95c4d:	kmovd  %k0,%r11d
 3c95c51:	cmp    %al,%r11b
 3c95c54:	jne    3c95cca <foreign_debug_check_mixed_batch+0x13a>
 3c95c56:	mov    (%rsi),%r11
 3c95c59:	mov    0x80(%r11),%r11d
 3c95c60:	vpbroadcastq %r11,%zmm6
 3c95c66:	vpcmpgtq %zmm5,%zmm6,%k0{%k1}
 3c95c6c:	kmovd  %k0,%r11d
 3c95c70:	cmp    %al,%r11b
 3c95c73:	sete   %r11b
 3c95c77:	jne    3c95ccd <foreign_debug_check_mixed_batch+0x13d>
 3c95c79:	test   %dil,%dil
 3c95c7c:	je     3c95ccd <foreign_debug_check_mixed_batch+0x13d>
 3c95c7e:	cmp    $0xff,%dil
 3c95c82:	jne    3c95d82 <foreign_debug_check_mixed_batch+0x1f2>
 3c95c88:	vpbroadcastq %xmm5,%zmm4
 3c95c8e:	vpcmpneqq %zmm4,%zmm5,%k0
 3c95c95:	kmovd  %k0,%r11d
 3c95c99:	test   %r11b,%r11b
 3c95c9c:	jne    3c95d82 <foreign_debug_check_mixed_batch+0x1f2>
 3c95ca2:	mov    0xc(%rdx),%r11d
 3c95ca6:	mov    0x20(%rsi),%r14
 3c95caa:	vpbroadcastq (%r14,%r11,8),%zmm4
 3c95cb1:	jmp    3c95f0d <foreign_debug_check_mixed_batch+0x37d>
 3c95cb6:	xor    %r11d,%r11d
 3c95cb9:	vpsrlq $0x3d,%zmm4,%zmm5
 3c95cc0:	test   %r11b,%r11b
 3c95cc3:	jne    3c95cdd <foreign_debug_check_mixed_batch+0x14d>
 3c95cc5:	jmp    3c95f20 <foreign_debug_check_mixed_batch+0x390>
 3c95cca:	xor    %r11d,%r11d
 3c95ccd:	vpsrlq $0x3d,%zmm4,%zmm5
 3c95cd4:	test   %r11b,%r11b
 3c95cd7:	je     3c95f20 <foreign_debug_check_mixed_batch+0x390>
 3c95cdd:	vpcmpeqq -0x384f6cf(%rip){1to8},%zmm5,%k4{%k3}        # 446618 <foreign_debug_test_merge.lane_counts+0x10b8>
 3c95ce7:	kmovd  %k4,%ebp
 3c95ceb:	test   %bpl,%bpl
 3c95cee:	je     3c95f20 <foreign_debug_check_mixed_batch+0x390>
 3c95cf4:	vpsrlq $0x20,%zmm4,%zmm6
 3c95cfb:	vpandq -0x384f6e5(%rip){1to8},%zmm6,%zmm7        # 446620 <foreign_debug_test_merge.lane_counts+0x10c0>
 3c95d05:	movzbl %bpl,%r11d
 3c95d09:	tzcnt  %r11d,%r11d
 3c95d0e:	vpbroadcastq %r11,%zmm6
 3c95d14:	vpermq %zmm7,%zmm6,%zmm6
 3c95d1a:	vpcmpeqq %zmm6,%zmm7,%k0{%k4}
 3c95d20:	kmovd  %k0,%r11d
 3c95d24:	cmp    %bpl,%r11b
 3c95d27:	jne    3c95fa1 <foreign_debug_check_mixed_batch+0x411>
 3c95d2d:	vpandq -0x384f6ff(%rip){1to8},%zmm4,%zmm8        # 446638 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95d37:	vptestmq -0x384f719(%rip){1to8},%zmm4,%k5{%k4}        # 446628 <foreign_debug_test_merge.lane_counts+0x10c8>
 3c95d41:	mov    0x30(%rsi),%r11
 3c95d45:	vmovq  %xmm6,%r14
 3c95d4a:	lea    (%r14,%r14,4),%r14
 3c95d4e:	shl    $0x4,%r14
 3c95d52:	vpaddq %zmm2,%zmm8,%zmm7
 3c95d58:	vmovdqa64 %zmm8,%zmm7{%k5}
 3c95d5e:	vpcmpleuq 0x10(%r11,%r14,1){1to8},%zmm7,%k0{%k4}
 3c95d67:	kmovd  %k0,%r11d
 3c95d6b:	cmp    %bpl,%r11b
 3c95d6e:	jne    3c95fa1 <foreign_debug_check_mixed_batch+0x411>
 3c95d74:	and    %r10b,%bpl
 3c95d77:	je     3c95f25 <foreign_debug_check_mixed_batch+0x395>
 3c95d7d:	jmp    3c95fa1 <foreign_debug_check_mixed_batch+0x411>
 3c95d82:	mov    0x20(%rsi),%r11
 3c95d86:	cmp    $0xff,%dil
 3c95d8a:	je     3c95d97 <foreign_debug_check_mixed_batch+0x207>
 3c95d8c:	test   $0x1,%dil
 3c95d90:	jne    3c95e03 <foreign_debug_check_mixed_batch+0x273>
 3c95d92:	xor    %r12d,%r12d
 3c95d95:	jmp    3c95e0b <foreign_debug_check_mixed_batch+0x27b>
 3c95d97:	mov    $0x410,%bp
 3c95d9b:	vmovdqa -0x384e1e3(%rip),%ymm8        # 447bc0 <foreign_order_sort.masks8+0x12e8>
 3c95da3:	vmovdqa -0x384e20b(%rip),%ymm4        # 447ba0 <foreign_order_sort.masks8+0x12c8>
 3c95dab:	kmovd  %ebp,%k4
 3c95daf:	mov    $0x4104,%bp
 3c95db3:	vmovdqu32 0x8c(%rdx),%zmm5{%k4}{z}
 3c95dbd:	kmovd  %ebp,%k4
 3c95dc1:	mov    $0x1041,%bp
 3c95dc5:	vmovdqu32 0x4c(%rdx),%zmm6{%k4}{z}
 3c95dcf:	kmovd  %ebp,%k4
 3c95dd3:	vmovdqu32 0xc(%rdx),%zmm7{%k4}{z}
 3c95ddd:	kxnorb %k0,%k0,%k4
 3c95de1:	vpermi2d %zmm6,%zmm7,%zmm8
 3c95de7:	vpermt2d %zmm5,%zmm4,%zmm8
 3c95ded:	vpxor  %xmm4,%xmm4,%xmm4
 3c95df1:	vpmovzxdq %ymm8,%zmm5
 3c95df7:	vpgatherqq (%r11,%zmm5,8),%zmm4{%k4}
 3c95dfe:	jmp    3c95f0d <foreign_debug_check_mixed_batch+0x37d>
 3c95e03:	mov    0xc(%rdx),%r14d
 3c95e07:	mov    (%r11,%r14,8),%r12
 3c95e0b:	test   $0x2,%dil
 3c95e0f:	jne    3c95e16 <foreign_debug_check_mixed_batch+0x286>
 3c95e11:	xor    %r13d,%r13d
 3c95e14:	jmp    3c95e1e <foreign_debug_check_mixed_batch+0x28e>
 3c95e16:	mov    0x24(%rdx),%r14d
 3c95e1a:	mov    (%r11,%r14,8),%r13
 3c95e1e:	test   $0x4,%dil
 3c95e22:	jne    3c95e28 <foreign_debug_check_mixed_batch+0x298>
 3c95e24:	xor    %ebp,%ebp
 3c95e26:	jmp    3c95e30 <foreign_debug_check_mixed_batch+0x2a0>
 3c95e28:	mov    0x3c(%rdx),%r14d
 3c95e2c:	mov    (%r11,%r14,8),%rbp
 3c95e30:	test   $0x8,%dil
 3c95e34:	jne    3c95e41 <foreign_debug_check_mixed_batch+0x2b1>
 3c95e36:	movq   $0x0,0x8(%rsp)
 3c95e3f:	jmp    3c95e4e <foreign_debug_check_mixed_batch+0x2be>
 3c95e41:	mov    0x54(%rdx),%r14d
 3c95e45:	mov    (%r11,%r14,8),%r14
 3c95e49:	mov    %r14,0x8(%rsp)
 3c95e4e:	test   $0x10,%dil
 3c95e52:	jne    3c95e5e <foreign_debug_check_mixed_batch+0x2ce>
 3c95e54:	movq   $0x0,(%rsp)
 3c95e5c:	jmp    3c95e6a <foreign_debug_check_mixed_batch+0x2da>
 3c95e5e:	mov    0x6c(%rdx),%r14d
 3c95e62:	mov    (%r11,%r14,8),%r14
 3c95e66:	mov    %r14,(%rsp)
 3c95e6a:	test   $0x20,%dil
 3c95e6e:	jne    3c95e75 <foreign_debug_check_mixed_batch+0x2e5>
 3c95e70:	xor    %r14d,%r14d
 3c95e73:	jmp    3c95e80 <foreign_debug_check_mixed_batch+0x2f0>
 3c95e75:	mov    0x84(%rdx),%r14d
 3c95e7c:	mov    (%r11,%r14,8),%r14
 3c95e80:	test   $0x40,%dil
 3c95e84:	jne    3c95e8b <foreign_debug_check_mixed_batch+0x2fb>
 3c95e86:	xor    %r15d,%r15d
 3c95e89:	jmp    3c95e96 <foreign_debug_check_mixed_batch+0x306>
 3c95e8b:	mov    0x9c(%rdx),%r15d
 3c95e92:	mov    (%r11,%r15,8),%r15
 3c95e96:	test   %dil,%dil
 3c95e99:	js     3c95ea0 <foreign_debug_check_mixed_batch+0x310>
 3c95e9b:	xor    %r11d,%r11d
 3c95e9e:	jmp    3c95ec1 <foreign_debug_check_mixed_batch+0x331>
 3c95ea0:	mov    %rbp,0x10(%rsp)
 3c95ea5:	mov    %r13,%rbp
 3c95ea8:	mov    %r12,%r13
 3c95eab:	mov    0xb4(%rdx),%r12d
 3c95eb2:	mov    (%r11,%r12,8),%r11
 3c95eb6:	mov    %r13,%r12
 3c95eb9:	mov    %rbp,%r13
 3c95ebc:	mov    0x10(%rsp),%rbp
 3c95ec1:	vmovq  (%rsp),%xmm6
 3c95ec6:	vmovq  %r11,%xmm4
 3c95ecb:	vmovq  %r15,%xmm5
 3c95ed0:	vmovq  %r12,%xmm7
 3c95ed5:	vpunpcklqdq %xmm4,%xmm5,%xmm4
 3c95ed9:	vmovq  %r14,%xmm5
 3c95ede:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c95ee2:	vmovq  %rbp,%xmm6
 3c95ee7:	vinserti128 $0x1,%xmm4,%ymm5,%ymm4
 3c95eed:	vmovq  0x8(%rsp),%xmm5
 3c95ef3:	vpunpcklqdq %xmm5,%xmm6,%xmm5
 3c95ef7:	vmovq  %r13,%xmm6
 3c95efc:	vpunpcklqdq %xmm6,%xmm7,%xmm6
 3c95f00:	vinserti128 $0x1,%xmm5,%ymm6,%ymm5
 3c95f06:	vinserti64x4 $0x1,%ymm4,%zmm5,%zmm4
 3c95f0d:	mov    $0x1,%r11b
 3c95f10:	vpsrlq $0x3d,%zmm4,%zmm5
 3c95f17:	test   %r11b,%r11b
 3c95f1a:	jne    3c95cdd <foreign_debug_check_mixed_batch+0x14d>
 3c95f20:	test   %r11b,%r11b
 3c95f23:	je     3c95fa1 <foreign_debug_check_mixed_batch+0x411>
 3c95f25:	vpcmpeqq -0x384f957(%rip){1to8},%zmm5,%k4{%k3}        # 4465d8 <foreign_debug_test_merge.lane_counts+0x1078>
 3c95f2f:	vpcmpeqq -0x384f939(%rip){1to8},%zmm5,%k0{%k3}        # 446600 <foreign_debug_test_merge.lane_counts+0x10a0>
 3c95f39:	kmovd  %k4,%r11d
 3c95f3d:	kmovd  %k0,%ebp
 3c95f41:	and    %r11b,%r10b
 3c95f44:	or     %bpl,%r10b
 3c95f47:	jne    3c95fa1 <foreign_debug_check_mixed_batch+0x411>
 3c95f49:	vpandq -0x384f943(%rip){1to8},%zmm4,%zmm5        # 446610 <foreign_debug_test_merge.lane_counts+0x10b0>
 3c95f53:	vptestmq -0x384f965(%rip){1to8},%zmm3,%k1{%k1}        # 4465f8 <foreign_debug_test_merge.lane_counts+0x1098>
 3c95f5d:	not    %dil
 3c95f60:	kmovd  %k2,%r10d
 3c95f64:	kmovd  %edi,%k2
 3c95f68:	or     %r11b,%dil
 3c95f6b:	mov    %r10d,%r11d
 3c95f6e:	vmovdqa64 %zmm2,%zmm4{%k2}{z}
 3c95f74:	not    %r11b
 3c95f77:	and    %al,%dil
 3c95f7a:	and    %r11b,%dil
 3c95f7d:	vpaddq %zmm2,%zmm5,%zmm4{%k4}
 3c95f83:	vpaddq -0x384f95d(%rip){1to8},%zmm4,%zmm4{%k1}        # 446630 <foreign_debug_test_merge.lane_counts+0x10d0>
 3c95f8d:	vpcmpnleuq -0x384f960(%rip){1to8},%zmm4,%k0        # 446638 <foreign_debug_test_merge.lane_counts+0x10d8>
 3c95f98:	kmovd  %k0,%r11d
 3c95f9c:	test   %dil,%r11b
 3c95f9f:	je     3c95fe4 <foreign_debug_check_mixed_batch+0x454>
 3c95fa1:	mov    %r8d,%eax
 3c95fa4:	add    %rcx,%rax
 3c95fa7:	lea    0x18(%rsp),%rdi
 3c95fac:	mov    %rcx,%rdx
 3c95faf:	mov    %r9,%r8
 3c95fb2:	mov    %rax,%rcx
 3c95fb5:	vzeroupper
 3c95fb8:	call   3c951e0 <foreign_debug_check>
 3c95fbd:	vmovdqu 0x28(%rsp),%ymm1
 3c95fc3:	vmovdqu 0x18(%rsp),%ymm0
 3c95fc9:	vmovdqu %ymm1,0x10(%rbx)
 3c95fce:	vmovdqu %ymm0,(%rbx)
 3c95fd2:	add    $0x48,%rsp
 3c95fd6:	pop    %rbx
 3c95fd7:	pop    %r12
 3c95fd9:	pop    %r13
 3c95fdb:	pop    %r14
 3c95fdd:	pop    %r15
 3c95fdf:	pop    %rbp
 3c95fe0:	vzeroupper
 3c95fe3:	ret
 3c95fe4:	vmovdqa64 -0x3857aee(%rip),%zmm2        # 43e500 <link_test_kinds.counts+0x7f20>
 3c95fee:	vpaddq %zmm0,%zmm1,%zmm1
 3c95ff4:	dec    %r8d
 3c95ff7:	shr    $1,%al
 3c95ff9:	mov    (%rdx),%rsi
 3c95ffc:	lea    (%r8,%r8,2),%rdi
 3c96000:	mov    (%rdx,%rdi,8),%rdx
 3c96004:	vpermq %zmm0,%zmm2,%zmm0
 3c9600a:	vpcmpleuq %zmm0,%zmm1,%k0
 3c96011:	kmovd  %k0,%ecx
 3c96015:	and    %al,%cl
 3c96017:	cmpq   $0xffffffffffffffff,(%r9)
 3c9601b:	jne    3c96020 <foreign_debug_check_mixed_batch+0x490>
 3c9601d:	mov    %rsi,(%r9)
 3c96020:	movzbl %r10b,%edi
 3c96024:	xor    %r10d,%r10d
 3c96027:	bt     %r8d,%edi
 3c9602b:	mov    $0xffffffffffffffff,%r8
 3c96032:	setb   %r10b
 3c96036:	lea    0x4(%rdx,%r10,4),%rdx
 3c9603b:	mov    0x8(%r9),%r10
 3c9603f:	cmp    %r10,%rsi
 3c96042:	cmovb  %r8,%rdx
 3c96046:	cmp    %cl,%al
 3c96048:	cmovne %r8,%rdx
 3c9604c:	cmp    $0xffffffffffffffff,%r10
 3c96050:	cmove  %r10,%rdx
 3c96054:	mov    %rdx,0x8(%r9)
 3c96058:	jmp    3c95fd2 <foreign_debug_check_mixed_batch+0x442>
 3c9605d:	int3
 3c9605e:	int3
 3c9605f:	int3
