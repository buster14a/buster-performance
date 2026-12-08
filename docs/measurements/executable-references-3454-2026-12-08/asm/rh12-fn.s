executable_resolve_symbols:             # @executable_resolve_symbols
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	pushq	%r15
	.cfi_def_cfa_offset 24
	pushq	%r14
	.cfi_def_cfa_offset 32
	pushq	%r13
	.cfi_def_cfa_offset 40
	pushq	%r12
	.cfi_def_cfa_offset 48
	pushq	%rbx
	.cfi_def_cfa_offset 56
	subq	$344, %rsp                      # imm = 0x158
	.cfi_def_cfa_offset 400
	.cfi_offset %rbx, -56
	.cfi_offset %r12, -48
	.cfi_offset %r13, -40
	.cfi_offset %r14, -32
	.cfi_offset %r15, -24
	.cfi_offset %rbp, -16
	movq	%rdx, %r14
	movl	108(%rdi), %edx
	movq	%rsi, %r15
	movl	$2147483647, %esi               # imm = 0x7FFFFFFF
                                        # kill: def $ecx killed $ecx def $rcx
	leal	-3(%rdx), %eax
	cmpl	$2147483647, %eax               # imm = 0x7FFFFFFF
	cmovbl	%eax, %esi
	xorl	%eax, %eax
	cmpl	$4, %edx
	cmovael	%esi, %eax
	cmpl	%r8d, %ecx
	jae	.LBB121_6
# %bb.1:
	movq	128(%rdi), %r10
	movq	32(%rdi), %r11
	vpbroadcastd	.LCPI121_0(%rip), %zmm8 # zmm8 = [2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648,2147483648]
	vpbroadcastd	.LCPI121_1(%rip), %zmm9 # zmm9 = [2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647,2147483647]
	vbroadcasti32x4	.LCPI121_13(%rip), %zmm11 # zmm11 = [255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0]
                                        # zmm11 = mem[0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3]
	vpbroadcastd	.LCPI121_3(%rip), %zmm12 # zmm12 = [4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289]
	vpbroadcastd	.LCPI121_4(%rip), %zmm13 # zmm13 = [2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2]
	vpbroadcastb	.LCPI121_14(%rip), %xmm14 # xmm14 = [7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7]
	vpbroadcastb	.LCPI121_15(%rip), %xmm15 # xmm15 = [15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15]
	vpbroadcastb	.LCPI121_16(%rip), %xmm16 # xmm16 = [6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6]
	vpbroadcastb	.LCPI121_17(%rip), %xmm17 # xmm17 = [48,48,48,48,48,48,48,48,48,48,48,48,48,48,48,48]
	vpbroadcastb	.LCPI121_18(%rip), %xmm18 # xmm18 = [32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,32]
	vpbroadcastq	.LCPI121_12(%rip), %zmm19 # zmm19 = [4294967295,4294967295,4294967295,4294967295,4294967295,4294967295,4294967295,4294967295]
	vpbroadcastd	.LCPI121_5(%rip), %zmm20 # zmm20 = [3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3]
	vpbroadcastd	.LCPI121_6(%rip), %zmm21 # zmm21 = [4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293]
	movq	%r9, 64(%rsp)                   # 8-byte Spill
	movq	120(%rdi), %rdx
	movq	160(%rdi), %r13
	movq	96(%rdi), %r12
	movq	480(%r15), %rbx
	movzbl	18(%r15), %r9d
	movzbl	19(%r15), %esi
	movq	8(%r14), %rbp
	vpbroadcastd	%eax, %zmm10
	movl	%r8d, 36(%rsp)                  # 4-byte Spill
	movq	%rdi, 40(%rsp)                  # 8-byte Spill
	movq	%r10, 120(%rsp)                 # 8-byte Spill
	movq	184(%rdi), %r10
	movq	%r11, 128(%rsp)                 # 8-byte Spill
	movq	832(%r15), %r11
	movq	%rdx, 136(%rsp)                 # 8-byte Spill
	movq	%r12, 104(%rsp)                 # 8-byte Spill
	movb	%r9b, 15(%rsp)                  # 1-byte Spill
	movb	%sil, 14(%rsp)                  # 1-byte Spill
	movq	%r13, 56(%rsp)                  # 8-byte Spill
	movq	%rbx, 88(%rsp)                  # 8-byte Spill
	movq	%rbp, 80(%rsp)                  # 8-byte Spill
	movq	%r10, 112(%rsp)                 # 8-byte Spill
	movq	%r11, 96(%rsp)                  # 8-byte Spill
	jmp	.LBB121_2
	.p2align	4
.LBB121_90:                             #   in Loop: Header=BB121_2 Depth=1
	movl	272(%rsp), %esi                 # 4-byte Reload
	movq	48(%rsp), %rdx                  # 8-byte Reload
	movl	%esi, %eax
	orl	%edx, %eax
	jne	.LBB121_91
.LBB121_92:                             #   in Loop: Header=BB121_2 Depth=1
	movl	36(%rsp), %r8d                  # 4-byte Reload
	movq	56(%rsp), %r13                  # 8-byte Reload
.LBB121_93:                             #   in Loop: Header=BB121_2 Depth=1
	addl	$16, %ecx
	cmpl	%r8d, %ecx
	jae	.LBB121_5
.LBB121_2:                              # =>This Loop Header: Depth=1
                                        #     Child Loop BB121_72 Depth 2
                                        #     Child Loop BB121_88 Depth 2
                                        #     Child Loop BB121_31 Depth 2
                                        #     Child Loop BB121_36 Depth 2
	movl	%r8d, %edx
	subl	%ecx, %edx
	movl	$-1, %eax
	movl	%ecx, %ecx
	shlxl	%edx, %eax, %ebp
	cmpl	$16, %edx
	movl	$65535, %eax                    # imm = 0xFFFF
	notl	%ebp
	cmovael	%eax, %ebp
	cmpb	$0, 15(%rsp)                    # 1-byte Folded Reload
	movl	$0, %eax
	je	.LBB121_12
# %bb.3:                                #   in Loop: Header=BB121_2 Depth=1
	movq	64(%r15), %rsi
	movq	792(%r15), %r9
	movl	%ecx, %edi
	shrl	$6, %edi
	movl	%ecx, %eax
	cmpq	%r9, %rdi
	jae	.LBB121_4
# %bb.7:                                #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%rsi,%rdi,8), %rdx
	andl	$63, %eax
	cmpl	$49, %eax
	jae	.LBB121_9
	jmp	.LBB121_11
	.p2align	4
.LBB121_4:                              #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
	andl	$63, %eax
	cmpl	$49, %eax
	jb	.LBB121_11
.LBB121_9:                              #   in Loop: Header=BB121_2 Depth=1
	leaq	1(%rdi), %r10
	cmpq	%r9, %r10
	jae	.LBB121_11
# %bb.10:                               #   in Loop: Header=BB121_2 Depth=1
	negb	%al
	shlxq	%rax, 8(%rsi,%rdi,8), %rax
	orq	%rax, %rdx
.LBB121_11:                             #   in Loop: Header=BB121_2 Depth=1
	movzwl	%bp, %eax
	andl	%edx, %eax
.LBB121_12:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
	cmpb	$2, 14(%rsp)                    # 1-byte Folded Reload
	jne	.LBB121_13
# %bb.14:                               #   in Loop: Header=BB121_2 Depth=1
	movq	72(%r15), %r11
	movq	792(%r15), %r10
	movl	%ecx, %edi
	movl	$4294967290, %r12d              # imm = 0xFFFFFFFA
	shrl	$6, %edi
	movl	%ecx, %esi
	cmpq	%r10, %rdi
	jae	.LBB121_15
# %bb.16:                               #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%r11,%rdi,8), %r9
	andl	$63, %esi
	cmpl	$49, %esi
	jae	.LBB121_18
	jmp	.LBB121_20
	.p2align	4
.LBB121_13:                             #   in Loop: Header=BB121_2 Depth=1
	movl	$4294967290, %r12d              # imm = 0xFFFFFFFA
	movl	%ebp, %r9d
	jmp	.LBB121_28
	.p2align	4
.LBB121_15:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r9d, %r9d
	andl	$63, %esi
	cmpl	$49, %esi
	jb	.LBB121_20
.LBB121_18:                             #   in Loop: Header=BB121_2 Depth=1
	leaq	1(%rdi), %rbx
	cmpq	%r10, %rbx
	jae	.LBB121_20
# %bb.19:                               #   in Loop: Header=BB121_2 Depth=1
	movl	%esi, %ebx
	negb	%bl
	shlxq	%rbx, 8(%r11,%rdi,8), %r11
	orq	%r11, %r9
.LBB121_20:                             #   in Loop: Header=BB121_2 Depth=1
	movzwl	%bp, %r11d
	andl	%r9d, %r11d
	movl	%ebp, %r9d
	je	.LBB121_28
# %bb.21:                               #   in Loop: Header=BB121_2 Depth=1
	movq	152(%r15), %r9
	cmpq	%r10, %rdi
	jae	.LBB121_22
# %bb.23:                               #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%r9,%rdi,8), %rdx
	cmpl	$49, %esi
	jae	.LBB121_25
	jmp	.LBB121_27
.LBB121_22:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
	cmpl	$49, %esi
	jb	.LBB121_27
.LBB121_25:                             #   in Loop: Header=BB121_2 Depth=1
	leaq	1(%rdi), %rbx
	cmpq	%r10, %rbx
	jae	.LBB121_27
# %bb.26:                               #   in Loop: Header=BB121_2 Depth=1
	negb	%sil
	shlxq	%rsi, 8(%r9,%rdi,8), %rsi
	orq	%rsi, %rdx
.LBB121_27:                             #   in Loop: Header=BB121_2 Depth=1
	andl	%r11d, %edx
	andnl	%ebp, %r11d, %r9d
.LBB121_28:                             #   in Loop: Header=BB121_2 Depth=1
	movq	136(%rsp), %rsi                 # 8-byte Reload
	kmovd	%ebp, %k2
	movq	128(%rsp), %rdi                 # 8-byte Reload
	vpxor	%xmm0, %xmm0, %xmm0
	movl	%eax, %r10d
	vmovdqu32	(%rsi,%rcx,4), %zmm3 {%k2} {z}
	vpcmpltud	%zmm10, %zmm3, %k1 {%k2}
	vextracti64x4	$1, %zmm3, %ymm2
	vptestmd	%zmm3, %zmm3, %k3 {%k1}
	kmovq	%k3, %k1
	kmovd	%k3, %esi
	vpgatherdd	(%rdi,%zmm3), %zmm0 {%k1}
	vpandd	%zmm11, %zmm0, %zmm0
	vpaddd	%zmm12, %zmm0, %zmm0
	vpcmpltud	%zmm13, %zmm0, %k1 {%k3}
	kmovd	%k1, %edi
	orl	%edi, %r10d
	andnl	%esi, %r10d, %r10d
	cmpw	%bp, %r10w
	jne	.LBB121_37
# %bb.29:                               #   in Loop: Header=BB121_2 Depth=1
	movq	120(%rsp), %rdi                 # 8-byte Reload
	movq	104(%rsp), %r10                 # 8-byte Reload
	kmovd	%ebp, %k1
	movzwl	%bp, %eax
	vpxor	%xmm0, %xmm0, %xmm0
	movq	96(%rsp), %r11                  # 8-byte Reload
	movq	88(%rsp), %rbx                  # 8-byte Reload
	movl	%eax, %esi
	shrl	$8, %esi
	vmovdqu64	(%rdi,%rcx,8), %zmm1 {%k1} {z}
	vpgatherdq	(%r10,%ymm3,8), %zmm0 {%k1}
	kmovd	%esi, %k1
	andnl	%ebp, %edx, %esi
	movq	80(%rsp), %rbp                  # 8-byte Reload
	vmovdqu64	64(%rdi,%rcx,8), %zmm3 {%k1} {z}
	vpaddq	%zmm0, %zmm1, %zmm0
	vpxor	%xmm1, %xmm1, %xmm1
	vpgatherdq	(%r10,%ymm2,8), %zmm1 {%k1}
	movq	112(%rsp), %r10                 # 8-byte Reload
	kmovd	%esi, %k1
	vpmovqd	%zmm0, %ymm0
	vpaddq	%zmm1, %zmm3, %zmm1
	vpmovqd	%zmm1, %ymm1
	vinserti64x4	$1, %ymm1, %zmm0, %zmm0
	vmovdqu32	%zmm0, (%r10,%rcx,4) {%k1}
	kmovd	%r9d, %k1
	vmovdqu32	(%r13,%rcx,4), %zmm0 {%k1} {z}
	vptestmd	%zmm0, %zmm0, %k0
	ktestw	%k1, %k0
	je	.LBB121_35
# %bb.30:                               #   in Loop: Header=BB121_2 Depth=1
	kandw	%k1, %k0, %k0
	kmovd	%k0, %esi
	movzwl	%si, %esi
	jmp	.LBB121_31
	.p2align	4
.LBB121_33:                             #   in Loop: Header=BB121_31 Depth=2
	movslq	(%r10,%rdi,4), %r9
	addq	%rbp, %r9
.LBB121_34:                             #   in Loop: Header=BB121_31 Depth=2
	movl	(%r13,%rdi,4), %edi
	blsrl	%esi, %esi
	movq	%r9, (%r11,%rdi,8)
	je	.LBB121_35
.LBB121_31:                             #   Parent Loop BB121_2 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	840(%r15), %r9
	xorl	%edi, %edi
	tzcntl	%esi, %edi
	addl	%ecx, %edi
	testq	%r9, %r9
	je	.LBB121_33
# %bb.32:                               #   in Loop: Header=BB121_31 Depth=2
	movq	(%r9,%rdi,8), %r9
	testq	%r9, %r9
	jne	.LBB121_34
	jmp	.LBB121_33
	.p2align	4
.LBB121_37:                             #   in Loop: Header=BB121_2 Depth=1
	movq	40(%rsp), %r13                  # 8-byte Reload
	vptestmd	%zmm3, %zmm3, %k0 {%k2}
	kmovq	%k3, %k4
	kshiftrw	$8, %k3, %k3
	vpxor	%xmm1, %xmm1, %xmm1
	vpxor	%xmm0, %xmm0, %xmm0
	notl	%esi
	movq	96(%r13), %rdx
	kmovd	%k0, %r9d
	andw	%r9w, %si
	vpgatherdq	(%rdx,%ymm3,8), %zmm1 {%k4}
	vpgatherdq	(%rdx,%ymm2,8), %zmm0 {%k3}
	je	.LBB121_39
# %bb.38:                               #   in Loop: Header=BB121_2 Depth=1
	movl	108(%r13), %r9d
	movq	32(%r13), %rdi
	movl	$4, %r8d
	movl	$15, %r10d
	vpaddd	%zmm21, %zmm3, %zmm5
	vpxor	%xmm7, %xmm7, %xmm7
	vpmovzxdq	%ymm2, %zmm2            # zmm2 = ymm2[0],zero,ymm2[1],zero,ymm2[2],zero,ymm2[3],zero,ymm2[4],zero,ymm2[5],zero,ymm2[6],zero,ymm2[7],zero
	vpmovzxdq	%ymm5, %zmm6            # zmm6 = ymm5[0],zero,ymm5[1],zero,ymm5[2],zero,ymm5[3],zero,ymm5[4],zero,ymm5[5],zero,ymm5[6],zero,ymm5[7],zero
	vextracti64x4	$1, %zmm5, %ymm5
	vpmovzxdq	%ymm5, %zmm5            # zmm5 = ymm5[0],zero,ymm5[1],zero,ymm5[2],zero,ymm5[3],zero,ymm5[4],zero,ymm5[5],zero,ymm5[6],zero,ymm5[7],zero
	cmpl	$4, %r9d
	cmovael	%r8d, %r9d
	bzhil	%r9d, %r10d, %r9d
	kmovd	%r9d, %k2
	vmovdqu8	(%rdi), %xmm4 {%k2} {z}
	kmovd	%esi, %k2
	vpcmpltud	%zmm20, %zmm3, %k3 {%k2}
	knotw	%k3, %k4
	kmovd	%k4, %r9d
	andl	%esi, %r9d
	shrl	$8, %esi
	movl	%r9d, %r10d
	kmovd	%r9d, %k5
	shrl	$8, %r10d
	kmovd	%r9d, %k4
	vpgatherqd	(%rdi,%zmm6), %ymm7 {%k5}
	kmovd	%r10d, %k5
	vpxor	%xmm6, %xmm6, %xmm6
	vpgatherqd	(%rdi,%zmm5), %ymm6 {%k5}
	vpmovzxdq	%ymm3, %zmm5            # zmm5 = ymm3[0],zero,ymm3[1],zero,ymm3[2],zero,ymm3[3],zero,ymm3[4],zero,ymm3[5],zero,ymm3[6],zero,ymm3[7],zero
	vpslld	$3, %zmm3, %zmm3
	vpbroadcastd	%xmm4, %zmm4
	vpsrlvd	%zmm3, %zmm4, %zmm3
	vinserti64x4	$1, %ymm6, %zmm7, %zmm6
	vpsrld	$24, %zmm6, %zmm4 {%k4} {z}
	vpandd	%zmm11, %zmm3, %zmm4 {%k3}
	vpaddd	%zmm12, %zmm4, %zmm3
	vpcmpltud	%zmm13, %zmm3, %k3 {%k2}
	vpgatherqq	(%rdx,%zmm5,8), %zmm1 {%k2}
	kmovd	%esi, %k2
	vpgatherqq	(%rdx,%zmm2,8), %zmm0 {%k2}
	korw	%k3, %k1, %k1
	kmovd	%k1, %edi
.LBB121_39:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r8d, %r8d
	cmpb	$1, (%r14)
	movzwl	%bp, %r11d
	movl	$0, %r9d
	movl	%r11d, 144(%rsp)                # 4-byte Spill
	jne	.LBB121_48
# %bb.40:                               #   in Loop: Header=BB121_2 Depth=1
	movq	72(%r15), %rsi
	movq	792(%r15), %r11
	movl	%ecx, %r10d
	shrl	$6, %r10d
	movl	%ecx, %edx
	cmpq	%r11, %r10
	jae	.LBB121_41
# %bb.42:                               #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%rsi,%r10,8), %r9
	andl	$63, %edx
	cmpl	$49, %edx
	jae	.LBB121_44
	jmp	.LBB121_47
	.p2align	4
.LBB121_35:                             #   in Loop: Header=BB121_2 Depth=1
	andl	%eax, %edx
	movl	$4294967290, %r9d               # imm = 0xFFFFFFFA
	je	.LBB121_93
	.p2align	4
.LBB121_36:                             #   Parent Loop BB121_2 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%eax, %eax
	tzcntl	%edx, %eax
	movl	1200(%r14), %edi
	addl	%ecx, %eax
	movl	(%r10,%rax,4), %esi
	movl	(%r13,%rax,4), %eax
	subl	%esi, %edi
	subq	976(%r14), %rsi
	blsrl	%edx, %edx
	leal	(%r9,%rdi), %edi
	leal	(%rdi,%rax,8), %eax
	movw	$9727, (%rbx,%rsi)              # imm = 0x25FF
	movl	%eax, 2(%rbx,%rsi)
	movw	$-28570, 6(%rbx,%rsi)           # imm = 0x9066
	jne	.LBB121_36
	jmp	.LBB121_93
.LBB121_41:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r9d, %r9d
	andl	$63, %edx
	cmpl	$49, %edx
	jb	.LBB121_47
.LBB121_44:                             #   in Loop: Header=BB121_2 Depth=1
	leaq	1(%r10), %rbx
	cmpq	%r11, %rbx
	jae	.LBB121_46
# %bb.45:                               #   in Loop: Header=BB121_2 Depth=1
	negb	%dl
	shlxq	%rdx, 8(%rsi,%r10,8), %rdx
	orq	%rdx, %r9
.LBB121_46:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r8d, %r8d
.LBB121_47:                             #   in Loop: Header=BB121_2 Depth=1
	movl	144(%rsp), %r11d                # 4-byte Reload
	andl	%r11d, %r9d
.LBB121_48:                             #   in Loop: Header=BB121_2 Depth=1
	movq	8(%r14), %rsi
	movq	128(%r13), %rdx
	kmovd	%ebp, %k1
	kmovw	%k0, %ebx
	movzwl	%di, %ebp
	movq	%rsi, 16(%rsp)                  # 8-byte Spill
	movl	%r11d, %esi
	shrl	$8, %esi
	vmovdqu64	(%rdx,%rcx,8), %zmm2 {%k1} {z}
	kmovd	%esi, %k1
	movl	$1, %esi
	vmovdqu64	64(%rdx,%rcx,8), %zmm4 {%k1} {z}
	movl	2448(%r14), %edx
	kmovd	%ebp, %k1
	addl	1008(%r14), %edx
	vpaddq	%zmm1, %zmm2, %zmm1
	vpaddq	%zmm0, %zmm4, %zmm2
	vpbroadcastd	%edx, %zmm4
	movl	24(%r15), %edx
	vpmovqd	%zmm1, %ymm0
	vpmovqd	%zmm2, %ymm3
	subq	%rcx, %rdx
	cmpq	$16, %rdx
	shlxl	%edx, %esi, %r10d
	vinserti64x4	$1, %ymm3, %zmm0, %zmm0
	cmovael	%r8d, %r10d
	andnl	%r11d, %ebx, %r11d
	vpsubd	%zmm4, %zmm0, %zmm0 {%k1}
	movl	%r10d, %edx
	andl	%ebp, %edx
	movl	%edx, %esi
	orl	%r11d, %esi
	je	.LBB121_49
# %bb.50:                               #   in Loop: Header=BB121_2 Depth=1
	movq	152(%r13), %rsi
	kmovd	%r11d, %k1
	movq	%r13, %r8
	movl	%ebp, 28(%rsp)                  # 4-byte Spill
	movl	%ebx, 208(%rsp)                 # 4-byte Spill
	vmovdqu8	(%rsi,%rcx), %xmm3 {%k1} {z}
	vpcmpeqb	%xmm14, %xmm3, %k0 {%k1}
	kmovw	%k0, %esi
	andnl	%esi, %r10d, %r13d
	movl	%esi, %ebp
	je	.LBB121_51
# %bb.52:                               #   in Loop: Header=BB121_2 Depth=1
	movq	16(%rsp), %rsi                  # 8-byte Reload
	movl	%r13d, %edi
	shrl	$8, %edi
	kmovd	%r13d, %k0
	kmovd	%edi, %k2
	kunpckbw	%k0, %k2, %k0
	addq	$-2147483648, %rsi              # imm = 0x80000000
	vpbroadcastq	%rsi, %zmm4
	vpsubq	%zmm4, %zmm2, %zmm2
	vpsubq	%zmm4, %zmm1, %zmm1
	vpcmpnleuq	%zmm19, %zmm1, %k3
	vpcmpnleuq	%zmm19, %zmm2, %k4
	kunpckbw	%k3, %k4, %k3
	kandw	%k0, %k3, %k0
	kmovw	%k0, %esi
	movq	%rsi, 48(%rsp)                  # 8-byte Spill
	jmp	.LBB121_53
.LBB121_49:                             #   in Loop: Header=BB121_2 Depth=1
	movq	%r13, %rdx
	movq	$0, 48(%rsp)                    # 8-byte Folded Spill
	movl	$0, 272(%rsp)                   # 4-byte Folded Spill
	xorl	%r13d, %r13d
	xorl	%esi, %esi
	movl	%ebp, %r8d
	jmp	.LBB121_54
.LBB121_51:                             #   in Loop: Header=BB121_2 Depth=1
	movq	$0, 48(%rsp)                    # 8-byte Folded Spill
.LBB121_53:                             #   in Loop: Header=BB121_2 Depth=1
	movq	144(%r8), %rsi
	vmovdqu8	(%rsi,%rcx), %xmm1 {%k1} {z}
	movl	%r10d, %esi
	orl	%r9d, %esi
	andnl	%r11d, %esi, %esi
	vpand	%xmm1, %xmm15, %xmm2
	vpandq	%xmm17, %xmm1, %xmm1
	vpcmpeqb	%xmm16, %xmm2, %k0 {%k1}
	kmovd	%esi, %k1
	vptestnmb	%xmm3, %xmm3, %k1 {%k1}
	kmovw	%k0, %r8d
	vpcmpeqb	%xmm18, %xmm1, %k0 {%k1}
	kmovw	%k0, %edi
	andnl	%edi, %r8d, %ebx
	orl	%ebp, %edi
	orl	%r13d, %ebx
	andnl	%esi, %edi, %esi
	movq	16(%rsp), %rdi                  # 8-byte Reload
	kmovd	%ebx, %k2
	movl	208(%rsp), %ebx                 # 4-byte Reload
	movl	%esi, 272(%rsp)                 # 4-byte Spill
	andnl	%r11d, %r13d, %esi
	orl	%edx, %esi
	andnl	%r11d, %ebp, %edx
	notl	%esi
	andl	%r9d, %edx
	kmovd	%esi, %k1
	movl	%ebp, %esi
	xorl	%edx, 144(%rsp)                 # 4-byte Folded Spill
	movq	40(%rsp), %rdx                  # 8-byte Reload
	vpbroadcastd	%edi, %zmm1
	vmovdqa32	%zmm0, %zmm0 {%k1} {z}
	orl	%ebp, %ebx
	movl	28(%rsp), %ebp                  # 4-byte Reload
	vpsubd	%zmm1, %zmm0, %zmm0 {%k2}
	orl	%ebp, %r8d
.LBB121_54:                             #   in Loop: Header=BB121_2 Depth=1
	movq	184(%rdx), %r11
	andl	%r9d, %ebx
	movl	%ebx, %r9d
	orl	%eax, %r9d
	movl	%ebx, 208(%rsp)                 # 4-byte Spill
	je	.LBB121_55
# %bb.56:                               #   in Loop: Header=BB121_2 Depth=1
	movq	152(%r15), %rdx
	movq	792(%r15), %rbx
	movl	%ecx, %edi
	shrl	$6, %edi
	movl	%r13d, 28(%rsp)                 # 4-byte Spill
	movl	%ecx, %r13d
	movq	%rdx, 72(%rsp)                  # 8-byte Spill
	cmpq	%rbx, %rdi
	jae	.LBB121_57
# %bb.58:                               #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%rdx,%rdi,8), %rdx
	andl	$63, %r13d
	cmpl	$49, %r13d
	jae	.LBB121_60
.LBB121_63:                             #   in Loop: Header=BB121_2 Depth=1
	movq	40(%rsp), %rbx                  # 8-byte Reload
	movl	28(%rsp), %edi                  # 4-byte Reload
	andl	%edx, %r9d
	je	.LBB121_64
.LBB121_65:                             #   in Loop: Header=BB121_2 Depth=1
	andnl	%ebp, %r10d, %edx
	orl	%edx, %edi
	andnl	%r9d, %edi, %edx
	kmovd	%edx, %k1
	vmovdqu32	(%r11,%rcx,4), %zmm0 {%k1}
	movq	160(%rbx), %r10
	testl	%esi, %esi
	jne	.LBB121_67
	jmp	.LBB121_69
.LBB121_55:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r9d, %r9d
	movq	%rdx, %rbx
	movq	160(%rbx), %r10
	testl	%esi, %esi
	jne	.LBB121_67
	jmp	.LBB121_69
.LBB121_57:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
	andl	$63, %r13d
	cmpl	$49, %r13d
	jb	.LBB121_63
.LBB121_60:                             #   in Loop: Header=BB121_2 Depth=1
	movl	%esi, 32(%rsp)                  # 4-byte Spill
	leaq	1(%rdi), %rsi
	cmpq	%rbx, %rsi
	jae	.LBB121_62
# %bb.61:                               #   in Loop: Header=BB121_2 Depth=1
	movq	72(%rsp), %rsi                  # 8-byte Reload
	negb	%r13b
	shlxq	%r13, 8(%rsi,%rdi,8), %rsi
	orq	%rsi, %rdx
.LBB121_62:                             #   in Loop: Header=BB121_2 Depth=1
	movl	32(%rsp), %esi                  # 4-byte Reload
	movq	40(%rsp), %rbx                  # 8-byte Reload
	movl	28(%rsp), %edi                  # 4-byte Reload
	andl	%edx, %r9d
	jne	.LBB121_65
.LBB121_64:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%r9d, %r9d
	movq	160(%rbx), %r10
	testl	%esi, %esi
	je	.LBB121_69
.LBB121_67:                             #   in Loop: Header=BB121_2 Depth=1
	cmpb	$0, 1(%r14)
	jne	.LBB121_69
# %bb.68:                               #   in Loop: Header=BB121_2 Depth=1
	kmovd	%esi, %k1
	vpminsd	%zmm0, %zmm9, %zmm9 {%k1}
	vpmaxsd	%zmm0, %zmm8, %zmm8 {%k1}
.LBB121_69:                             #   in Loop: Header=BB121_2 Depth=1
	movl	144(%rsp), %edx                 # 4-byte Reload
	kmovd	%edx, %k1
	movl	%r9d, %edx
	vmovdqu32	%zmm0, (%r11,%rcx,4) {%k1}
	testl	%r9d, %r9d
	jne	.LBB121_72
.LBB121_70:                             #   in Loop: Header=BB121_2 Depth=1
	testl	%eax, %r9d
	je	.LBB121_71
# %bb.76:                               #   in Loop: Header=BB121_2 Depth=1
	movq	112(%r15), %r12
	movq	792(%r15), %rbx
	movl	%ecx, %r13d
	shrl	$6, %r13d
	movl	%ecx, %edi
	cmpq	%rbx, %r13
	jae	.LBB121_77
# %bb.78:                               #   in Loop: Header=BB121_2 Depth=1
	shrxq	%rcx, (%r12,%r13,8), %rdx
	andl	$63, %edi
	cmpl	$49, %edi
	jae	.LBB121_80
	jmp	.LBB121_82
	.p2align	4
.LBB121_74:                             #   in Loop: Header=BB121_72 Depth=2
	movq	%r13, %rdi
	movl	(%r10,%rsi,4), %ebp
	subq	976(%r14), %rdi
.LBB121_75:                             #   in Loop: Header=BB121_72 Depth=2
	movl	1200(%r14), %ebx
	movq	480(%r15), %rsi
	subl	%r13d, %ebx
	blsrl	%edx, %edx
	movw	$9727, (%rsi,%rdi)              # imm = 0x25FF
	leal	(%r12,%rbx), %ebx
	leal	(%rbx,%rbp,8), %ebx
	movl	%ebx, 2(%rsi,%rdi)
	movw	$-28570, 6(%rsi,%rdi)           # imm = 0x9066
	je	.LBB121_70
.LBB121_72:                             #   Parent Loop BB121_2 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%edi, %edi
	tzcntl	%edx, %edi
	leal	(%rdi,%rcx), %esi
	btl	%edi, %eax
	movl	(%r11,%rsi,4), %r13d
	jae	.LBB121_74
# %bb.73:                               #   in Loop: Header=BB121_72 Depth=2
	movq	%r13, %rdi
	subq	976(%r14), %rdi
	movq	%rdi, %rbp
	shrq	$3, %rbp
	addl	7392(%r14), %ebp
	jmp	.LBB121_75
.LBB121_71:                             #   in Loop: Header=BB121_2 Depth=1
	movl	208(%rsp), %esi                 # 4-byte Reload
	jmp	.LBB121_83
.LBB121_77:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
	andl	$63, %edi
	cmpl	$49, %edi
	jb	.LBB121_82
.LBB121_80:                             #   in Loop: Header=BB121_2 Depth=1
	leaq	1(%r13), %rsi
	cmpq	%rbx, %rsi
	jae	.LBB121_82
# %bb.81:                               #   in Loop: Header=BB121_2 Depth=1
	negb	%dil
	shlxq	%rdi, 8(%r12,%r13,8), %rsi
	orq	%rsi, %rdx
.LBB121_82:                             #   in Loop: Header=BB121_2 Depth=1
	movl	208(%rsp), %esi                 # 4-byte Reload
	andnl	%r9d, %edx, %r9d
.LBB121_83:                             #   in Loop: Header=BB121_2 Depth=1
	andnl	%eax, %r9d, %eax
	notl	%eax
	andnl	%eax, %esi, %eax
	andl	144(%rsp), %eax                 # 4-byte Folded Reload
	cmpb	$2, 19(%r15)
	kmovd	%eax, %k1
	vmovdqu32	(%r10,%rcx,4), %zmm0 {%k1} {z}
	jne	.LBB121_84
# %bb.85:                               #   in Loop: Header=BB121_2 Depth=1
	movq	2448(%r14), %rdx
	jmp	.LBB121_86
	.p2align	4
.LBB121_84:                             #   in Loop: Header=BB121_2 Depth=1
	xorl	%edx, %edx
.LBB121_86:                             #   in Loop: Header=BB121_2 Depth=1
	vptestmd	%zmm0, %zmm0, %k0 {%k1}
	movl	272(%rsp), %eax                 # 4-byte Reload
	kmovw	%k0, %esi
	andnl	%esi, %eax, %edi
	movq	%rsi, 144(%rsp)                 # 8-byte Spill
	je	.LBB121_90
# %bb.87:                               #   in Loop: Header=BB121_2 Depth=1
	movq	832(%r15), %r9
	movq	840(%r15), %r13
	jmp	.LBB121_88
	.p2align	4
.LBB121_94:                             #   in Loop: Header=BB121_88 Depth=2
	movq	16(%rsp), %rsi                  # 8-byte Reload
	movq	%r15, %r12
	movq	(%r13,%rax,8), %r15
	addq	%rbp, %rsi
	testq	%r15, %r15
	cmovneq	%r15, %rsi
	movq	%r12, %r15
.LBB121_95:                             #   in Loop: Header=BB121_88 Depth=2
	movl	(%r10,%rax,4), %eax
	shrxl	%ebx, %r8d, %ebx
	addq	%rdx, %rbp
	testb	$1, %bl
	cmoveq	%rsi, %rbp
	blsrl	%edi, %edi
	movq	%rbp, (%r9,%rax,8)
	je	.LBB121_90
.LBB121_88:                             #   Parent Loop BB121_2 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%ebx, %ebx
	tzcntl	%edi, %ebx
	leal	(%rbx,%rcx), %eax
	movslq	(%r11,%rax,4), %rbp
	testq	%r13, %r13
	jne	.LBB121_94
# %bb.89:                               #   in Loop: Header=BB121_88 Depth=2
	movq	16(%rsp), %rsi                  # 8-byte Reload
	addq	%rbp, %rsi
	jmp	.LBB121_95
.LBB121_91:                             #   in Loop: Header=BB121_2 Depth=1
	movq	144(%rsp), %rax                 # 8-byte Reload
	movq	40(%rsp), %rdi                  # 8-byte Reload
	movq	400(%rsp), %r9
	shll	$16, %edx
	shlq	$48, %r8
	movq	%rcx, 16(%rsp)                  # 8-byte Spill
	vmovdqu64	%zmm8, 144(%rsp)        # 64-byte Spill
	vmovdqu64	%zmm9, 208(%rsp)        # 64-byte Spill
	vmovdqu64	%zmm10, 272(%rsp)       # 64-byte Spill
	orl	%esi, %edx
	movq	16(%rsp), %rcx                  # 8-byte Reload
                                        # kill: def $ecx killed $ecx killed $rcx
	andl	%esi, %eax
	movq	%r15, %rsi
	shlq	$32, %rax
	orq	%rdx, %rax
	movq	%r14, %rdx
	orq	%rax, %r8
	vzeroupper
	callq	executable_resolve_rare
	vpbroadcastd	.LCPI121_6(%rip), %zmm21 # zmm21 = [4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293,4294967293]
	vpbroadcastd	.LCPI121_5(%rip), %zmm20 # zmm20 = [3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3]
	vpbroadcastq	.LCPI121_12(%rip), %zmm19 # zmm19 = [4294967295,4294967295,4294967295,4294967295,4294967295,4294967295,4294967295,4294967295]
	vpbroadcastb	.LCPI121_18(%rip), %xmm18 # xmm18 = [32,32,32,32,32,32,32,32,32,32,32,32,32,32,32,32]
	vpbroadcastb	.LCPI121_17(%rip), %xmm17 # xmm17 = [48,48,48,48,48,48,48,48,48,48,48,48,48,48,48,48]
	vpbroadcastb	.LCPI121_16(%rip), %xmm16 # xmm16 = [6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6]
	vpbroadcastb	.LCPI121_15(%rip), %xmm15 # xmm15 = [15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15]
	vpbroadcastb	.LCPI121_14(%rip), %xmm14 # xmm14 = [7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7]
	vpbroadcastd	.LCPI121_4(%rip), %zmm13 # zmm13 = [2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2]
	vpbroadcastd	.LCPI121_3(%rip), %zmm12 # zmm12 = [4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289]
	vbroadcasti32x4	.LCPI121_13(%rip), %zmm11 # zmm11 = [255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0]
                                        # zmm11 = mem[0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3]
	vmovdqu64	272(%rsp), %zmm10       # 64-byte Reload
	vmovdqu64	208(%rsp), %zmm9        # 64-byte Reload
	vmovdqu64	144(%rsp), %zmm8        # 64-byte Reload
	movq	16(%rsp), %rcx                  # 8-byte Reload
	jmp	.LBB121_92
.LBB121_5:
	vextracti64x4	$1, %zmm9, %ymm0
	movq	64(%rsp), %r9                   # 8-byte Reload
	vpminsd	%ymm0, %ymm9, %ymm0
	vextracti128	$1, %ymm0, %xmm1
	vpminsd	%xmm1, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm1              # xmm1 = xmm0[2,3,2,3]
	vpminsd	%xmm1, %xmm0, %xmm0
	vpshufd	$85, %xmm0, %xmm1               # xmm1 = xmm0[1,1,1,1]
	vpminsd	%xmm1, %xmm0, %xmm0
	vmovd	%xmm0, %eax
	vextracti64x4	$1, %zmm8, %ymm0
	vpmaxsd	%ymm0, %ymm8, %ymm0
	vextracti128	$1, %ymm0, %xmm1
	vpmaxsd	%xmm1, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm1              # xmm1 = xmm0[2,3,2,3]
	vpmaxsd	%xmm1, %xmm0, %xmm0
	vpshufd	$85, %xmm0, %xmm1               # xmm1 = xmm0[1,1,1,1]
	vpmaxsd	%xmm1, %xmm0, %xmm0
	vmovd	%xmm0, %edx
	cmpl	%edx, %eax
	jle	.LBB121_96
.LBB121_6:
	movq	8(%r9), %rax
	jmp	.LBB121_99
.LBB121_96:
	movslq	%eax, %rcx
	movslq	%edx, %rax
	cmpq	%rcx, (%r9)
	jle	.LBB121_98
# %bb.97:
	movq	%rcx, (%r9)
.LBB121_98:
	movq	8(%r9), %rcx
	cmpq	%rax, %rcx
	cmovgq	%rcx, %rax
.LBB121_99:
	movq	%rax, 8(%r9)
	addq	$344, %rsp                      # imm = 0x158
	.cfi_def_cfa_offset 56
	popq	%rbx
	.cfi_def_cfa_offset 48
	popq	%r12
	.cfi_def_cfa_offset 40
	popq	%r13
	.cfi_def_cfa_offset 32
	popq	%r14
	.cfi_def_cfa_offset 24
	popq	%r15
	.cfi_def_cfa_offset 16
	popq	%rbp
	.cfi_def_cfa_offset 8
	vzeroupper
	retq
.Lfunc_end121:
