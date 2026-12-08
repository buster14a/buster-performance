executable_resolve:                     # @executable_resolve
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
	subq	$248, %rsp
	.cfi_def_cfa_offset 304
	.cfi_offset %rbx, -56
	.cfi_offset %r12, -48
	.cfi_offset %r13, -40
	.cfi_offset %r14, -32
	.cfi_offset %r15, -24
	.cfi_offset %rbp, -16
	movq	%rdx, %r10
	movq	thread_context@GOTTPOFF(%rip), %rdx
	movl	%ecx, %r12d
	movq	%r8, 72(%rsp)                   # 8-byte Spill
	movl	%fs:4(%rdx), %ecx
	testl	%ecx, %ecx
	je	.LBB98_165
# %bb.1:
	movzbl	(%r10), %eax
	vmovdqa	.L__const.executable_resolve.absolute_bounds(%rip), %xmm0
	movq	%rsi, %r15
	movq	480(%rsi), %r14
	movl	%fs:(%rdx), %esi
	xorl	%edx, %edx
	movb	%al, 22(%rsp)                   # 1-byte Spill
	movl	192(%rdi), %eax
	decl	%eax
	divl	%ecx
                                        # kill: def $eax killed $eax def $rax
	movl	%eax, %r8d
	imull	%esi, %r8d
                                        # kill: def $edx killed $edx def $rdx
	xorl	%ecx, %ecx
	cmpl	%edx, %esi
	vmovdqa	%xmm0, 128(%rsp)
	movq	%r10, 24(%rsp)                  # 8-byte Spill
	movq	%rdi, 32(%rsp)                  # 8-byte Spill
	movq	%r14, 104(%rsp)                 # 8-byte Spill
	movq	%r12, 48(%rsp)                  # 8-byte Spill
	cmovbl	%esi, %edx
	adcl	$0, %eax
	leal	(%r8,%rdx), %esi
	leal	1(%r8,%rdx), %ebp
	movl	108(%rdi), %edx
	leal	1(%rax,%rsi), %r11d
	movl	$2147483647, %eax               # imm = 0x7FFFFFFF
	leal	-3(%rdx), %esi
	cmpl	$2147483647, %esi               # imm = 0x7FFFFFFF
	cmovbl	%esi, %eax
	cmpl	$4, %edx
	cmovbl	%ecx, %eax
	cmpl	%r11d, %ebp
	jae	.LBB98_47
# %bb.2:
	movzbl	18(%r15), %edx
	vbroadcasti32x4	.LCPI98_12(%rip), %zmm5 # zmm5 = [255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0]
                                        # zmm5 = mem[0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3]
	vpbroadcastd	.LCPI98_1(%rip), %zmm6  # zmm6 = [4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289]
	vpbroadcastd	.LCPI98_2(%rip), %zmm7  # zmm7 = [2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2]
	movq	120(%rdi), %rcx
	movq	128(%rdi), %r9
	movq	32(%rdi), %r8
	movzbl	19(%r15), %esi
	movq	160(%rdi), %r13
	movq	184(%rdi), %rbx
	movq	96(%rdi), %rdi
	movq	832(%r15), %r12
	vpbroadcastd	%eax, %zmm4
	movl	%r11d, 56(%rsp)                 # 4-byte Spill
	vmovdqu64	%zmm4, 176(%rsp)        # 64-byte Spill
	movb	%dl, 23(%rsp)                   # 1-byte Spill
	movq	8(%r10), %rdx
	movq	%rcx, 120(%rsp)                 # 8-byte Spill
	movq	%r9, 88(%rsp)                   # 8-byte Spill
	movq	%r8, 112(%rsp)                  # 8-byte Spill
	movq	%rdi, 80(%rsp)                  # 8-byte Spill
	movb	%sil, 40(%rsp)                  # 1-byte Spill
	movq	%rdx, 64(%rsp)                  # 8-byte Spill
	jmp	.LBB98_5
	.p2align	4
.LBB98_3:                               #   in Loop: Header=BB98_5 Depth=1
	movq	72(%rsp), %rax                  # 8-byte Reload
	movq	32(%rsp), %rdi                  # 8-byte Reload
	andnl	%ecx, %r8d, %r8d
	leaq	128(%rsp), %r9
	movq	%r15, %rsi
	movq	%r10, %rdx
	movl	%ebp, %ecx
	movq	%rax, (%rsp)
	vzeroupper
	callq	executable_resolve_others
	vpbroadcastd	.LCPI98_2(%rip), %zmm7  # zmm7 = [2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2]
	vpbroadcastd	.LCPI98_1(%rip), %zmm6  # zmm6 = [4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289,4294967289]
	vbroadcasti32x4	.LCPI98_12(%rip), %zmm5 # zmm5 = [255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0,255,0,0,0]
                                        # zmm5 = mem[0,1,2,3,0,1,2,3,0,1,2,3,0,1,2,3]
	vmovdqu64	176(%rsp), %zmm4        # 64-byte Reload
	movq	24(%rsp), %r10                  # 8-byte Reload
	movl	56(%rsp), %r11d                 # 4-byte Reload
.LBB98_4:                               #   in Loop: Header=BB98_5 Depth=1
	addl	$16, %ebp
	cmpl	%r11d, %ebp
	jae	.LBB98_48
.LBB98_5:                               # =>This Loop Header: Depth=1
                                        #     Child Loop BB98_41 Depth 2
                                        #     Child Loop BB98_46 Depth 2
                                        #     Child Loop BB98_34 Depth 2
                                        #     Child Loop BB98_44 Depth 2
	movl	%r11d, %ecx
	subl	%ebp, %ecx
	movl	$-1, %edi
	movl	$65535, %eax                    # imm = 0xFFFF
	movl	%ebp, %ebp
	shlxl	%ecx, %edi, %edx
	cmpl	$16, %ecx
	notl	%edx
	cmovael	%eax, %edx
	cmpb	$0, 23(%rsp)                    # 1-byte Folded Reload
	je	.LBB98_12
# %bb.6:                                #   in Loop: Header=BB98_5 Depth=1
	movq	64(%r15), %rsi
	movq	792(%r15), %r8
	movl	%ebp, %edi
	shrl	$6, %edi
	movl	%ebp, %ecx
	cmpq	%r8, %rdi
	jae	.LBB98_8
# %bb.7:                                #   in Loop: Header=BB98_5 Depth=1
	shrxq	%rbp, (%rsi,%rdi,8), %rax
	andl	$63, %ecx
	cmpl	$49, %ecx
	jae	.LBB98_9
	jmp	.LBB98_11
	.p2align	4
.LBB98_8:                               #   in Loop: Header=BB98_5 Depth=1
	xorl	%eax, %eax
	andl	$63, %ecx
	cmpl	$49, %ecx
	jb	.LBB98_11
.LBB98_9:                               #   in Loop: Header=BB98_5 Depth=1
	leaq	1(%rdi), %r9
	cmpq	%r8, %r9
	jae	.LBB98_11
# %bb.10:                               #   in Loop: Header=BB98_5 Depth=1
	negb	%cl
	shlxq	%rcx, 8(%rsi,%rdi,8), %rcx
	orq	%rcx, %rax
.LBB98_11:                              #   in Loop: Header=BB98_5 Depth=1
	movzwl	%dx, %edi
	andl	%eax, %edi
	notl	%edi
.LBB98_12:                              #   in Loop: Header=BB98_5 Depth=1
	cmpb	$2, 40(%rsp)                    # 1-byte Folded Reload
	jne	.LBB98_15
# %bb.13:                               #   in Loop: Header=BB98_5 Depth=1
	movq	72(%r15), %rax
	movq	792(%r15), %r10
	movl	%ebp, %r9d
	shrl	$6, %r9d
	movl	%ebp, %r8d
	cmpq	%r10, %r9
	jae	.LBB98_16
# %bb.14:                               #   in Loop: Header=BB98_5 Depth=1
	shrxq	%rbp, (%rax,%r9,8), %rsi
	andl	$63, %r8d
	cmpl	$49, %r8d
	jae	.LBB98_17
	jmp	.LBB98_19
	.p2align	4
.LBB98_15:                              #   in Loop: Header=BB98_5 Depth=1
	movzwl	%dx, %ecx
	xorl	%eax, %eax
	movw	$-1, %si
	jmp	.LBB98_29
	.p2align	4
.LBB98_16:                              #   in Loop: Header=BB98_5 Depth=1
	xorl	%esi, %esi
	andl	$63, %r8d
	cmpl	$49, %r8d
	jb	.LBB98_19
.LBB98_17:                              #   in Loop: Header=BB98_5 Depth=1
	leaq	1(%r9), %rcx
	cmpq	%r10, %rcx
	jae	.LBB98_19
# %bb.18:                               #   in Loop: Header=BB98_5 Depth=1
	movl	%r8d, %ecx
	negb	%cl
	shlxq	%rcx, 8(%rax,%r9,8), %rax
	orq	%rax, %rsi
.LBB98_19:                              #   in Loop: Header=BB98_5 Depth=1
	movzwl	%dx, %ecx
	andl	%ecx, %esi
	je	.LBB98_23
# %bb.20:                               #   in Loop: Header=BB98_5 Depth=1
	movq	152(%r15), %r11
	cmpq	%r10, %r9
	jae	.LBB98_24
# %bb.21:                               #   in Loop: Header=BB98_5 Depth=1
	shrxq	%rbp, (%r11,%r9,8), %rax
	cmpl	$49, %r8d
	jae	.LBB98_25
.LBB98_22:                              #   in Loop: Header=BB98_5 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
	jmp	.LBB98_28
.LBB98_23:                              #   in Loop: Header=BB98_5 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
	xorl	%eax, %eax
	movw	$-1, %si
	jmp	.LBB98_29
.LBB98_24:                              #   in Loop: Header=BB98_5 Depth=1
	xorl	%eax, %eax
	cmpl	$49, %r8d
	jb	.LBB98_22
.LBB98_25:                              #   in Loop: Header=BB98_5 Depth=1
	leaq	1(%r9), %r14
	cmpq	%r10, %r14
	jae	.LBB98_27
# %bb.26:                               #   in Loop: Header=BB98_5 Depth=1
	negb	%r8b
	shlxq	%r8, 8(%r11,%r9,8), %r8
	orq	%r8, %rax
.LBB98_27:                              #   in Loop: Header=BB98_5 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
	movq	104(%rsp), %r14                 # 8-byte Reload
.LBB98_28:                              #   in Loop: Header=BB98_5 Depth=1
	movl	56(%rsp), %r11d                 # 4-byte Reload
	andl	%esi, %eax
	notl	%esi
.LBB98_29:                              #   in Loop: Header=BB98_5 Depth=1
	movq	120(%rsp), %r8                  # 8-byte Reload
	kmovd	%edx, %k1
	vpxor	%xmm1, %xmm1, %xmm1
	vmovdqu32	(%r8,%rbp,4), %zmm0 {%k1} {z}
	movq	112(%rsp), %r8                  # 8-byte Reload
	vpcmpltud	%zmm4, %zmm0, %k2
	vptestmd	%zmm0, %zmm0, %k0 {%k2}
	kandw	%k1, %k0, %k1
	kmovq	%k1, %k2
	vpgatherdd	(%r8,%zmm0), %zmm1 {%k2}
	kmovd	%k1, %r8d
	movzwl	%r8w, %r8d
	vpandd	%zmm5, %zmm1, %zmm1
	vpaddd	%zmm6, %zmm1, %zmm1
	vpcmpltud	%zmm7, %zmm1, %k0 {%k1}
	kmovd	%k0, %r9d
	andnl	%r8d, %r9d, %r8d
	andl	%edi, %r8d
	cmpl	%ecx, %r8d
	jne	.LBB98_36
# %bb.30:                               #   in Loop: Header=BB98_5 Depth=1
	movq	88(%rsp), %r8                   # 8-byte Reload
	movq	80(%rsp), %r9                   # 8-byte Reload
	kmovd	%ecx, %k1
	movl	%ecx, %edi
	vpxor	%xmm1, %xmm1, %xmm1
	shrl	$8, %edi
	andl	%edx, %esi
	vmovdqu64	(%r8,%rbp,8), %zmm2 {%k1} {z}
	vpgatherdq	(%r9,%ymm0,8), %zmm1 {%k1}
	kmovd	%edi, %k1
	vextracti64x4	$1, %zmm0, %ymm0
	andnl	%edx, %eax, %edi
	vmovdqu64	64(%r8,%rbp,8), %zmm3 {%k1} {z}
	vpaddq	%zmm1, %zmm2, %zmm1
	vpxor	%xmm2, %xmm2, %xmm2
	vpgatherdq	(%r9,%ymm0,8), %zmm2 {%k1}
	kmovd	%edi, %k1
	movl	$4294967290, %r9d               # imm = 0xFFFFFFFA
	vpmovqd	%zmm1, %ymm1
	vpaddq	%zmm2, %zmm3, %zmm0
	vpmovqd	%zmm0, %ymm0
	vinserti64x4	$1, %ymm0, %zmm1, %zmm0
	vmovdqu32	%zmm0, (%rbx,%rbp,4) {%k1}
	kmovd	%esi, %k1
	vmovdqu32	(%r13,%rbp,4), %zmm0 {%k1} {z}
	vptestmd	%zmm0, %zmm0, %k0
	ktestw	%k1, %k0
	je	.LBB98_43
# %bb.31:                               #   in Loop: Header=BB98_5 Depth=1
	kandw	%k1, %k0, %k0
	movq	%r12, %r8
	kmovd	%k0, %edx
	movzwl	%dx, %edx
	jmp	.LBB98_34
	.p2align	4
.LBB98_32:                              #   in Loop: Header=BB98_34 Depth=2
	movslq	(%rbx,%rsi,4), %rdi
	addq	64(%rsp), %rdi                  # 8-byte Folded Reload
.LBB98_33:                              #   in Loop: Header=BB98_34 Depth=2
	movl	(%r13,%rsi,4), %esi
	blsrl	%edx, %edx
	movq	%rdi, (%r8,%rsi,8)
	je	.LBB98_43
.LBB98_34:                              #   Parent Loop BB98_5 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	840(%r15), %rdi
	xorl	%esi, %esi
	tzcntl	%edx, %esi
	addl	%ebp, %esi
	testq	%rdi, %rdi
	je	.LBB98_32
# %bb.35:                               #   in Loop: Header=BB98_34 Depth=2
	movq	(%rdi,%rsi,8), %rdi
	testq	%rdi, %rdi
	jne	.LBB98_33
	jmp	.LBB98_32
	.p2align	4
.LBB98_36:                              #   in Loop: Header=BB98_5 Depth=1
	testl	%r8d, %r8d
	je	.LBB98_3
# %bb.37:                               #   in Loop: Header=BB98_5 Depth=1
	movq	88(%rsp), %rdi                  # 8-byte Reload
	movq	80(%rsp), %r9                   # 8-byte Reload
	movl	%r8d, %edx
	kmovd	%r8d, %k1
	shrl	$8, %edx
	vpxor	%xmm1, %xmm1, %xmm1
	vpxor	%xmm3, %xmm3, %xmm3
	andl	%r8d, %esi
	vmovdqu64	(%rdi,%rbp,8), %zmm2 {%k1} {z}
	vpgatherdq	(%r9,%ymm0,8), %zmm1 {%k1}
	kmovd	%edx, %k1
	vextracti64x4	$1, %zmm0, %ymm0
	andnl	%r8d, %eax, %edx
	vmovdqu64	64(%rdi,%rbp,8), %zmm4 {%k1} {z}
	vpgatherdq	(%r9,%ymm0,8), %zmm3 {%k1}
	kmovd	%edx, %k1
	vpaddq	%zmm1, %zmm2, %zmm1
	vpaddq	%zmm3, %zmm4, %zmm0
	vpmovqd	%zmm1, %ymm1
	vpmovqd	%zmm0, %ymm0
	vinserti64x4	$1, %ymm0, %zmm1, %zmm0
	vmovdqu32	%zmm0, (%rbx,%rbp,4) {%k1}
	kmovd	%esi, %k1
	vmovdqu32	(%r13,%rbp,4), %zmm0 {%k1} {z}
	vptestmd	%zmm0, %zmm0, %k0
	ktestw	%k1, %k0
	je	.LBB98_45
# %bb.38:                               #   in Loop: Header=BB98_5 Depth=1
	kandw	%k1, %k0, %k0
	movq	%r12, %r9
	kmovd	%k0, %edx
	movzwl	%dx, %edx
	jmp	.LBB98_41
	.p2align	4
.LBB98_39:                              #   in Loop: Header=BB98_41 Depth=2
	movslq	(%rbx,%rsi,4), %rdi
	addq	64(%rsp), %rdi                  # 8-byte Folded Reload
.LBB98_40:                              #   in Loop: Header=BB98_41 Depth=2
	movl	(%r13,%rsi,4), %esi
	blsrl	%edx, %edx
	movq	%rdi, (%r9,%rsi,8)
	je	.LBB98_45
.LBB98_41:                              #   Parent Loop BB98_5 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	840(%r15), %rdi
	xorl	%esi, %esi
	tzcntl	%edx, %esi
	addl	%ebp, %esi
	testq	%rdi, %rdi
	je	.LBB98_39
# %bb.42:                               #   in Loop: Header=BB98_41 Depth=2
	movq	(%rdi,%rsi,8), %rdi
	testq	%rdi, %rdi
	jne	.LBB98_40
	jmp	.LBB98_39
	.p2align	4
.LBB98_43:                              #   in Loop: Header=BB98_5 Depth=1
	andl	%ecx, %eax
	je	.LBB98_4
	.p2align	4
.LBB98_44:                              #   Parent Loop BB98_5 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%ecx, %ecx
	tzcntl	%eax, %ecx
	movl	1200(%r10), %esi
	addl	%ebp, %ecx
	movl	(%rbx,%rcx,4), %edx
	movl	(%r13,%rcx,4), %ecx
	subl	%edx, %esi
	subq	976(%r10), %rdx
	blsrl	%eax, %eax
	leal	(%r9,%rsi), %esi
	leal	(%rsi,%rcx,8), %ecx
	movw	$9727, (%r14,%rdx)              # imm = 0x25FF
	movl	%ecx, 2(%r14,%rdx)
	movw	$-28570, 6(%r14,%rdx)           # imm = 0x9066
	jne	.LBB98_44
	jmp	.LBB98_4
	.p2align	4
.LBB98_45:                              #   in Loop: Header=BB98_5 Depth=1
	andl	%r8d, %eax
	movl	$4294967290, %r9d               # imm = 0xFFFFFFFA
	je	.LBB98_3
	.p2align	4
.LBB98_46:                              #   Parent Loop BB98_5 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%edx, %edx
	tzcntl	%eax, %edx
	movl	1200(%r10), %edi
	addl	%ebp, %edx
	movl	(%rbx,%rdx,4), %esi
	movl	(%r13,%rdx,4), %edx
	subl	%esi, %edi
	subq	976(%r10), %rsi
	blsrl	%eax, %eax
	leal	(%r9,%rdi), %edi
	leal	(%rdi,%rdx,8), %edx
	movw	$9727, (%r14,%rsi)              # imm = 0x25FF
	movl	%edx, 2(%r14,%rsi)
	movw	$-28570, 6(%r14,%rsi)           # imm = 0x9066
	jne	.LBB98_46
	jmp	.LBB98_3
.LBB98_47:
	movabsq	$9223372036854775807, %rcx      # imm = 0x7FFFFFFFFFFFFFFF
	leaq	1(%rcx), %rax
	jmp	.LBB98_49
.LBB98_48:
	movq	128(%rsp), %rcx
	movq	136(%rsp), %rax
	movq	48(%rsp), %r12                  # 8-byte Reload
.LBB98_49:
	movq	816(%r15), %rsi
	movzbl	22(%rsp), %r8d                  # 1-byte Folded Reload
	leal	(%r12,%r12), %edi
	movq	32(%rsp), %rbp                  # 8-byte Reload
	movq	%rcx, (%rsi,%rdi,8)
	movl	%r8d, %edx
	movq	816(%r15), %rcx
	xorb	$1, %dl
	testl	%r12d, %r12d
	movq	%rax, 8(%rcx,%rdi,8)
	sete	%cl
	orb	%dl, %cl
	jne	.LBB98_52
# %bb.50:
	movq	144(%r15), %rcx
	movl	%r12d, %eax
	cmpl	$8, %r12d
	jae	.LBB98_54
# %bb.51:
	movl	$1, %r9d
	xorl	%edx, %edx
	movl	$1, %r13d
	jmp	.LBB98_64
.LBB98_52:
	movq	368(%r15), %rax
	movq	400(%r15), %rcx
	movq	376(%r15), %rdi
	movl	$1, %r9d
	movq	%rax, 96(%rsp)                  # 8-byte Spill
	movq	%rcx, 56(%rsp)                  # 8-byte Spill
	testb	%r8b, %r8b
	je	.LBB98_56
# %bb.53:
	movl	$1, %r13d
	jmp	.LBB98_67
.LBB98_54:
	cmpl	$32, %r12d
	jae	.LBB98_57
# %bb.55:
	movl	$1, %r9d
	xorl	%edx, %edx
	movl	$1, %r13d
	jmp	.LBB98_61
.LBB98_56:
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movl	$1, %r13d
	xorl	%eax, %eax
	jmp	.LBB98_68
.LBB98_57:
	vpmovsxbq	.LCPI98_13(%rip), %xmm0 # xmm0 = [1,0]
	vmovdqa64	.LCPI98_4(%rip), %zmm6  # zmm6 = [0,1,2,3,4,5,6,7]
	vpbroadcastq	.LCPI98_5(%rip), %zmm7  # zmm7 = [32,32,32,32,32,32,32,32]
	movl	%eax, %edx
	andl	$-32, %edx
	vpxor	%xmm5, %xmm5, %xmm5
	vpxor	%xmm8, %xmm8, %xmm8
	vpxor	%xmm9, %xmm9, %xmm9
	vpxor	%xmm2, %xmm2, %xmm2
	vpxor	%xmm3, %xmm3, %xmm3
	vpxor	%xmm4, %xmm4, %xmm4
	movq	%rdx, %rsi
	vmovdqa64	%zmm0, %zmm1
	.p2align	4
.LBB98_58:                              # =>This Inner Loop Header: Depth=1
	vpsllq	$8, %zmm6, %zmm10
	kxnorb	%k0, %k0, %k1
	vpxor	%xmm11, %xmm11, %xmm11
	vpaddq	%zmm7, %zmm6, %zmm6
	addq	$-32, %rsi
	vpgatherqq	104(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm0, %zmm11, %zmm0
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	2152(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm5, %zmm11, %zmm5
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	4200(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm8, %zmm11, %zmm8
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	6248(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm9, %zmm11, %zmm9
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	112(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm1, %zmm11, %zmm1
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	2160(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm2, %zmm11, %zmm2
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	4208(%rcx,%zmm10), %zmm11 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm3, %zmm11, %zmm3
	vpxor	%xmm11, %xmm11, %xmm11
	vpgatherqq	6256(%rcx,%zmm10), %zmm11 {%k1}
	vpaddq	%zmm4, %zmm11, %zmm4
	jne	.LBB98_58
# %bb.59:
	vpaddq	%zmm0, %zmm5, %zmm0
	vpaddq	%zmm1, %zmm2, %zmm1
	vpaddq	%zmm0, %zmm8, %zmm0
	vpaddq	%zmm0, %zmm9, %zmm0
	vextracti64x4	$1, %zmm0, %ymm5
	vpaddq	%zmm5, %zmm0, %zmm0
	vextracti128	$1, %ymm0, %xmm5
	vpaddq	%xmm5, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm5              # xmm5 = xmm0[2,3,2,3]
	vpaddq	%xmm5, %xmm0, %xmm0
	vmovq	%xmm0, %r9
	vpaddq	%zmm1, %zmm3, %zmm0
	vpaddq	%zmm0, %zmm4, %zmm0
	vextracti64x4	$1, %zmm0, %ymm1
	vpaddq	%zmm1, %zmm0, %zmm0
	vextracti128	$1, %ymm0, %xmm1
	vpaddq	%xmm1, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm1              # xmm1 = xmm0[2,3,2,3]
	vpaddq	%xmm1, %xmm0, %xmm0
	vmovq	%xmm0, %r13
	cmpl	%eax, %edx
	je	.LBB98_66
# %bb.60:
	testb	$24, %al
	je	.LBB98_64
.LBB98_61:
	movq	%rdx, %rsi
	vpbroadcastq	%rsi, %zmm2
	vporq	.LCPI98_4(%rip), %zmm2, %zmm2
	vpbroadcastq	.LCPI98_6(%rip), %zmm3  # zmm3 = [8,8,8,8,8,8,8,8]
	movl	%eax, %edx
	andl	$-8, %edx
	vmovq	%r9, %xmm1
	vmovq	%r13, %xmm0
	subq	%rdx, %rsi
	.p2align	4
.LBB98_62:                              # =>This Inner Loop Header: Depth=1
	vpsllq	$8, %zmm2, %zmm4
	kxnorb	%k0, %k0, %k1
	vpxor	%xmm5, %xmm5, %xmm5
	vpaddq	%zmm3, %zmm2, %zmm2
	addq	$8, %rsi
	vpgatherqq	104(%rcx,%zmm4), %zmm5 {%k1}
	kxnorb	%k0, %k0, %k1
	vpaddq	%zmm1, %zmm5, %zmm1
	vpxor	%xmm5, %xmm5, %xmm5
	vpgatherqq	112(%rcx,%zmm4), %zmm5 {%k1}
	vpaddq	%zmm0, %zmm5, %zmm0
	jne	.LBB98_62
# %bb.63:
	vextracti64x4	$1, %zmm1, %ymm2
	vpaddq	%zmm2, %zmm1, %zmm1
	vextracti128	$1, %ymm1, %xmm2
	vpaddq	%xmm2, %xmm1, %xmm1
	vpshufd	$238, %xmm1, %xmm2              # xmm2 = xmm1[2,3,2,3]
	vpaddq	%xmm2, %xmm1, %xmm1
	vmovq	%xmm1, %r9
	vextracti64x4	$1, %zmm0, %ymm1
	vpaddq	%zmm1, %zmm0, %zmm0
	vextracti128	$1, %ymm0, %xmm1
	vpaddq	%xmm1, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm1              # xmm1 = xmm0[2,3,2,3]
	vpaddq	%xmm1, %xmm0, %xmm0
	vmovq	%xmm0, %r13
	cmpl	%eax, %edx
	je	.LBB98_66
.LBB98_64:
	subq	%rdx, %rax
	shlq	$8, %rdx
	leaq	112(%rdx,%rcx), %rcx
	.p2align	4
.LBB98_65:                              # =>This Inner Loop Header: Depth=1
	addq	-8(%rcx), %r9
	addq	(%rcx), %r13
	addq	$256, %rcx                      # imm = 0x100
	decq	%rax
	jne	.LBB98_65
.LBB98_66:
	movq	368(%r15), %rax
	movq	376(%r15), %rdi
	movq	400(%r15), %rcx
	movq	%rax, 96(%rsp)                  # 8-byte Spill
	movq	%rcx, 56(%rsp)                  # 8-byte Spill
.LBB98_67:
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movq	792(%r15), %rax
.LBB98_68:
	movq	%rcx, %rdx
	movl	%fs:4(%rcx), %ecx
	testq	%rcx, %rcx
	je	.LBB98_165
# %bb.69:
	movl	%fs:(%rdx), %esi
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_71
# %bb.70:
	xorl	%edx, %edx
	divq	%rcx
	jmp	.LBB98_72
.LBB98_71:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%ecx
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_72:
	movq	%rax, %r8
	imulq	%rsi, %r8
	cmpq	%rdx, %rsi
	movq	%rdx, %rbx
	movq	%r15, 40(%rsp)                  # 8-byte Spill
	cmovbq	%rsi, %rbx
	addq	%r8, %rbx
	cmpq	%rdx, %rsi
	adcq	%rbx, %rax
	cmpq	%rax, %rbx
	jae	.LBB98_96
# %bb.73:
	addq	$6, 96(%rsp)                    # 8-byte Folded Spill
	movl	$1, %r14d
	movq	%rdi, 72(%rsp)                  # 8-byte Spill
	movq	%rax, 176(%rsp)                 # 8-byte Spill
	jmp	.LBB98_75
	.p2align	4
.LBB98_74:                              #   in Loop: Header=BB98_75 Depth=1
	incq	%rbx
	movl	$1, %r14d
	cmpq	176(%rsp), %rbx                 # 8-byte Folded Reload
	jae	.LBB98_95
.LBB98_75:                              # =>This Loop Header: Depth=1
                                        #     Child Loop BB98_78 Depth 2
                                        #     Child Loop BB98_84 Depth 2
	movq	72(%r15), %rax
	movq	(%rax,%rbx,8), %rax
	testq	%rax, %rax
	je	.LBB98_74
# %bb.76:                               #   in Loop: Header=BB98_75 Depth=1
	movq	120(%rbp), %rcx
	movq	%rbx, %rdx
	shlq	$6, %rdx
	xorl	%r12d, %r12d
	movq	%rdx, 88(%rsp)                  # 8-byte Spill
                                        # kill: def $edx killed $edx killed $rdx def $rdx
	andl	$-64, %edx
	jmp	.LBB98_78
	.p2align	4
.LBB98_77:                              #   in Loop: Header=BB98_78 Depth=2
	xorl	%esi, %esi
	orq	%rsi, %r12
	blsrq	%rax, %rax
	je	.LBB98_81
.LBB98_78:                              #   Parent Loop BB98_75 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%esi, %esi
	tzcntq	%rax, %rsi
	leaq	(%rsi,%rdx), %rdi
	cmpl	$0, (%rcx,%rdi,4)
	jne	.LBB98_77
# %bb.79:                               #   in Loop: Header=BB98_78 Depth=2
	movq	152(%rbp), %r8
	cmpb	$7, (%r8,%rdi)
	je	.LBB98_77
# %bb.80:                               #   in Loop: Header=BB98_78 Depth=2
	shlxq	%rsi, %r14, %rsi
	orq	%rsi, %r12
	blsrq	%rax, %rax
	jne	.LBB98_78
	.p2align	4
.LBB98_81:                              #   in Loop: Header=BB98_75 Depth=1
	testq	%r12, %r12
	je	.LBB98_74
# %bb.82:                               #   in Loop: Header=BB98_75 Depth=1
	movq	96(%rsp), %rcx                  # 8-byte Reload
	leaq	(%r9,%r9,2), %rax
	vpxor	%xmm0, %xmm0, %xmm0
	vmovdqa	%xmm0, 144(%rsp)
	movw	$0, 160(%rsp)
	movq	%rbx, 80(%rsp)                  # 8-byte Spill
	leaq	(%rcx,%rax,8), %rsi
	jmp	.LBB98_84
	.p2align	4
.LBB98_83:                              #   in Loop: Header=BB98_84 Depth=2
	movq	168(%rbp), %rax
	movq	80(%rsp), %rbx                  # 8-byte Reload
	leaq	1(%r13,%rdi), %r13
	addq	$24, %rsi
	movl	%r9d, (%rax,%r14,4)
	incq	%r9
	blsrq	%r12, %r12
	je	.LBB98_74
.LBB98_84:                              #   Parent Loop BB98_75 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	152(%r15), %rdx
	movq	88(%rsp), %rax                  # 8-byte Reload
	xorl	%ecx, %ecx
	tzcntq	%r12, %rcx
	movq	%rsi, 120(%rsp)                 # 8-byte Spill
	movq	%r9, 64(%rsp)                   # 8-byte Spill
	movq	(%rdx,%rbx,8), %rdx
	addq	%rcx, %rax
	btq	%rcx, %rdx
	jae	.LBB98_86
# %bb.85:                               #   in Loop: Header=BB98_84 Depth=2
	movq	184(%rbp), %rdx
	movq	160(%rbp), %rcx
	movl	%eax, %r14d
	movl	$4294967290, %esi               # imm = 0xFFFFFFFA
	movl	(%rdx,%r14,4), %eax
	movl	1200(%r10), %edx
	movl	(%rcx,%r14,4), %ecx
	subl	%eax, %edx
	subq	976(%r10), %rax
	addl	%esi, %edx
	movq	104(%rsp), %rsi                 # 8-byte Reload
	leal	(%rdx,%rcx,8), %ecx
	movw	$9727, (%rsi,%rax)              # imm = 0x25FF
	movl	%ecx, 2(%rsi,%rax)
	movw	$-28570, 6(%rsi,%rax)           # imm = 0x9066
	jmp	.LBB98_87
	.p2align	4
.LBB98_86:                              #   in Loop: Header=BB98_84 Depth=2
	xorl	%ecx, %ecx
	subl	8(%r10), %ecx
	movq	184(%rbp), %rdx
	movl	%eax, %r14d
	movl	%ecx, (%rdx,%r14,4)
.LBB98_87:                              #   in Loop: Header=BB98_84 Depth=2
	movq	152(%rbp), %rax
	movq	112(%rbp), %rcx
	movq	56(%rsp), %rsi                  # 8-byte Reload
	movq	8(%rbp), %rdx
	movzbl	(%rax,%r14), %r15d
	movl	(%rcx,%r14,4), %eax
	movq	(%rbp), %rcx
	leaq	(%rsi,%r13), %rbx
	movq	%rbx, %rdi
	movl	(%rdx,%rax,4), %ebp
	movq	(%rcx,%rax,8), %rsi
	cmpl	$5, %r15d
	sete	112(%rsp)                       # 1-byte Folded Spill
	cmpl	$2, %r15d
	sete	23(%rsp)                        # 1-byte Folded Spill
	movq	%rbp, %rdx
	vzeroupper
	callq	memcpy@PLT
	movq	%rbp, %rdi
	movb	$0, (%rbp,%rbx)
	movq	32(%rsp), %rbp                  # 8-byte Reload
	movl	$1, %esi
	movl	$160, %r8d
	movq	144(%rbp), %rax
	movzbl	(%rax,%r14), %eax
	movl	%eax, %edx
	andl	$15, %edx
	movl	%eax, %ecx
	andl	$48, %ecx
	cmpl	$5, %edx
	cmovel	%esi, %edx
	movq	120(%rsp), %rsi                 # 8-byte Reload
	cmpl	$48, %ecx
	cmovel	%r8d, %ecx
	shrb	$6, %al
	orl	%edx, %ecx
	movl	%r13d, -6(%rsi)
	movb	%cl, -2(%rsi)
	movb	%al, -1(%rsi)
	vmovdqa	144(%rsp), %xmm0
	vmovdqu	%xmm0, (%rsi)
	movzwl	160(%rsp), %eax
	movw	%ax, 16(%rsi)
	cmpl	$5, %r15d
	je	.LBB98_89
# %bb.88:                               #   in Loop: Header=BB98_84 Depth=2
	cmpl	$2, %r15d
	jne	.LBB98_90
.LBB98_89:                              #   in Loop: Header=BB98_84 Depth=2
	movq	176(%rbp), %rax
	movzwl	(%rax,%r14,2), %eax
	jmp	.LBB98_91
	.p2align	4
.LBB98_90:                              #   in Loop: Header=BB98_84 Depth=2
	xorl	%eax, %eax
.LBB98_91:                              #   in Loop: Header=BB98_84 Depth=2
	movq	64(%rsp), %r9                   # 8-byte Reload
	movq	72(%rsp), %rdx                  # 8-byte Reload
	movq	40(%rsp), %r15                  # 8-byte Reload
	movq	24(%rsp), %r10                  # 8-byte Reload
	movzwl	%ax, %ecx
	movw	$1, %ax
	cmpl	%ecx, 176(%r15)
	jbe	.LBB98_93
# %bb.92:                               #   in Loop: Header=BB98_84 Depth=2
	movq	184(%r15), %rax
	movzwl	(%rax,%rcx,2), %eax
	cmpw	$1, %ax
	adcl	$0, %eax
.LBB98_93:                              #   in Loop: Header=BB98_84 Depth=2
	testq	%rdx, %rdx
	je	.LBB98_83
# %bb.94:                               #   in Loop: Header=BB98_84 Depth=2
	movzbl	23(%rsp), %ecx                  # 1-byte Folded Reload
	orb	112(%rsp), %cl                  # 1-byte Folded Reload
	movl	$0, %ecx
	cmovel	%ecx, %eax
	movw	%ax, (%rdx,%r9,2)
	jmp	.LBB98_83
.LBB98_95:
	movq	thread_context@GOTTPOFF(%rip), %rax
	movq	48(%rsp), %r12                  # 8-byte Reload
	movl	%fs:4(%rax), %ecx
	testl	%ecx, %ecx
	je	.LBB98_165
.LBB98_96:
	movq	thread_context@GOTTPOFF(%rip), %rdx
	movq	7976(%r10), %rax
	movl	%ecx, %esi
	movl	%fs:(%rdx), %ecx
	decq	%rax
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_98
# %bb.97:
	xorl	%edx, %edx
	divq	%rsi
	jmp	.LBB98_99
.LBB98_98:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%esi
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_99:
	movq	%rax, %rsi
	imulq	%rcx, %rsi
	cmpq	%rdx, %rcx
	cmovbq	%rcx, %rdx
	leaq	1(%rdx,%rsi), %rcx
	adcq	%rcx, %rax
	cmpq	%rax, %rcx
	jae	.LBB98_138
# %bb.100:
	leaq	link_fixup_kinds(%rip), %rdx
	jmp	.LBB98_104
	.p2align	4
.LBB98_101:                             #   in Loop: Header=BB98_104 Depth=1
	movq	40(%rsp), %r15                  # 8-byte Reload
.LBB98_102:                             #   in Loop: Header=BB98_104 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
.LBB98_103:                             #   in Loop: Header=BB98_104 Depth=1
	movq	848(%r15), %rdi
	movq	%rsi, (%rdi,%rcx,8)
	incq	%rcx
	cmpq	%rax, %rcx
	jae	.LBB98_138
.LBB98_104:                             # =>This Loop Header: Depth=1
                                        #     Child Loop BB98_107 Depth 2
                                        #     Child Loop BB98_119 Depth 2
	movq	824(%r15), %r9
	movq	7952(%r10), %r8
	movq	%rcx, %rsi
	shlq	$18, %rsi
	xorl	%edi, %edi
	testq	%r8, %r8
	je	.LBB98_109
# %bb.105:                              #   in Loop: Header=BB98_104 Depth=1
	movq	%r8, %r10
	jmp	.LBB98_107
	.p2align	4
.LBB98_106:                             #   in Loop: Header=BB98_107 Depth=2
	leaq	1(%r11,%rdi), %rdi
	cmpq	%r10, %rdi
	jae	.LBB98_109
.LBB98_107:                             #   Parent Loop BB98_104 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	%r10, %r11
	subq	%rdi, %r11
	shrq	%r11
	leaq	(%r11,%rdi), %rbx
	movq	%rbx, %r14
	shlq	$5, %r14
	movq	8(%r9,%r14), %r15
	addq	(%r9,%r14), %r15
	cmpq	%rsi, %r15
	jbe	.LBB98_106
# %bb.108:                              #   in Loop: Header=BB98_107 Depth=2
	movq	%rbx, %r10
	cmpq	%r10, %rdi
	jb	.LBB98_107
.LBB98_109:                             #   in Loop: Header=BB98_104 Depth=1
	cmpq	%r8, %rdi
	jae	.LBB98_101
# %bb.110:                              #   in Loop: Header=BB98_104 Depth=1
	shlq	$5, %rdi
	movq	40(%rsp), %r15                  # 8-byte Reload
	movl	24(%r9,%rdi), %r10d
	testq	%r10, %r10
	je	.LBB98_102
# %bb.111:                              #   in Loop: Header=BB98_104 Depth=1
	addq	%rdi, %r9
	movq	%rsi, %r8
	movq	(%r9), %rdi
	subq	%rdi, %r8
	jbe	.LBB98_102
# %bb.112:                              #   in Loop: Header=BB98_104 Depth=1
	movq	8(%r9), %r9
	cmpq	$262144, %r9                    # imm = 0x40000
	ja	.LBB98_116
# %bb.113:                              #   in Loop: Header=BB98_104 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
	addq	%rdi, %r9
	movq	%r9, %rsi
	jmp	.LBB98_103
.LBB98_116:                             #   in Loop: Header=BB98_104 Depth=1
	movq	80(%rbp), %r9
	movq	88(%rbp), %r11
	movl	(%r9,%r10,4), %ebx
	movl	(%r11,%r10,4), %r10d
	movq	200(%rbp), %r9
	addl	%ebx, %r10d
	cmpl	%r10d, %ebx
	jae	.LBB98_126
# %bb.117:                              #   in Loop: Header=BB98_104 Depth=1
	movl	%ebx, %r11d
	movl	%r10d, %ebp
	jmp	.LBB98_119
	.p2align	4
.LBB98_118:                             #   in Loop: Header=BB98_119 Depth=2
	movl	%r15d, %ebp
	cmpl	%ebp, %r11d
	jae	.LBB98_121
.LBB98_119:                             #   Parent Loop BB98_104 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movl	%ebp, %r14d
	subl	%r11d, %r14d
	shrl	%r14d
	leal	(%r14,%r11), %r15d
	movl	(%r9,%r15,4), %r12d
	cmpq	%r12, %r8
	jbe	.LBB98_118
# %bb.120:                              #   in Loop: Header=BB98_119 Depth=2
	leal	1(%r14,%r11), %r11d
	cmpl	%ebp, %r11d
	jb	.LBB98_119
.LBB98_121:                             #   in Loop: Header=BB98_104 Depth=1
	cmpl	%ebx, %r11d
	jbe	.LBB98_127
# %bb.122:                              #   in Loop: Header=BB98_104 Depth=1
	movq	32(%rsp), %r14                  # 8-byte Reload
	leal	-1(%r11), %ebx
	movq	40(%rsp), %r15                  # 8-byte Reload
	movq	48(%rsp), %r12                  # 8-byte Reload
	movq	224(%r14), %r14
	movzbl	(%r14,%rbx), %r14d
	movl	(%r9,%rbx,4), %ebx
	movl	%r14d, %ebp
	andb	$126, %bpl
	cmpb	$14, %bpl
	jne	.LBB98_129
# %bb.123:                              #   in Loop: Header=BB98_104 Depth=1
	cmpl	%r10d, %r11d
	jae	.LBB98_125
# %bb.124:                              #   in Loop: Header=BB98_104 Depth=1
	movl	%r11d, %r14d
	movl	(%r9,%r14,4), %ebp
	cmpl	%ebx, %ebp
	cmoval	%ebp, %ebx
.LBB98_125:                             #   in Loop: Header=BB98_104 Depth=1
	movq	32(%rsp), %rbp                  # 8-byte Reload
	addq	$4, %rbx
	jmp	.LBB98_130
.LBB98_126:                             #   in Loop: Header=BB98_104 Depth=1
	movl	%ebx, %r11d
	cmpl	%r10d, %r11d
	jae	.LBB98_102
	jmp	.LBB98_131
.LBB98_127:                             #   in Loop: Header=BB98_104 Depth=1
	movq	40(%rsp), %r15                  # 8-byte Reload
	movq	48(%rsp), %r12                  # 8-byte Reload
	movq	32(%rsp), %rbp                  # 8-byte Reload
	cmpl	%r10d, %r11d
	jae	.LBB98_102
	jmp	.LBB98_131
.LBB98_129:                             #   in Loop: Header=BB98_104 Depth=1
	andl	$127, %r14d
	movq	32(%rsp), %rbp                  # 8-byte Reload
	shll	$4, %r14d
	movzbl	8(%r14,%rdx), %r14d
	addq	%r14, %rbx
.LBB98_130:                             #   in Loop: Header=BB98_104 Depth=1
	leaq	(%rbx,%rdi), %r14
	cmpq	%r8, %rbx
	cmovaq	%r14, %rsi
	cmpl	%r10d, %r11d
	jae	.LBB98_102
.LBB98_131:                             #   in Loop: Header=BB98_104 Depth=1
	movq	224(%rbp), %rbx
	movl	%r11d, %r12d
	movzbl	(%rbx,%r12), %r15d
	movl	(%r9,%r12,4), %ebx
	movl	%r15d, %r14d
	andl	$127, %r14d
	andb	$126, %r15b
	cmpb	$14, %r15b
	jne	.LBB98_135
# %bb.132:                              #   in Loop: Header=BB98_104 Depth=1
	xorl	%r15d, %r15d
	cmpb	$14, %r14b
	movq	%rbx, %r14
	sete	%bpl
	incl	%r11d
	cmpl	%r10d, %r11d
	jae	.LBB98_134
# %bb.133:                              #   in Loop: Header=BB98_104 Depth=1
	movl	%r11d, %r10d
	movl	(%r9,%r10,4), %r14d
	cmpl	%ebx, %r14d
	cmovbel	%ebx, %r14d
.LBB98_134:                             #   in Loop: Header=BB98_104 Depth=1
	movb	%bpl, %r15b
	movq	48(%rsp), %r12                  # 8-byte Reload
	movq	32(%rsp), %rbp                  # 8-byte Reload
	movl	$0, %r9d
	addq	$3, %r15
	cmpq	%rbx, %r15
	cmovbeq	%r15, %r9
	addq	$4, %r14
	jmp	.LBB98_136
.LBB98_135:                             #   in Loop: Header=BB98_104 Depth=1
	xorl	%r10d, %r10d
	cmpb	$2, %r15b
	movl	$0, %r9d
	movq	48(%rsp), %r12                  # 8-byte Reload
	sete	%r10b
	addl	%r10d, %r10d
	cmpq	%rbx, %r10
	cmovbeq	%r10, %r9
	shll	$4, %r14d
	movzbl	8(%r14,%rdx), %r14d
	addq	%rbx, %r14
.LBB98_136:                             #   in Loop: Header=BB98_104 Depth=1
	movq	40(%rsp), %r15                  # 8-byte Reload
	movq	24(%rsp), %r10                  # 8-byte Reload
	subq	%r9, %rbx
	cmpq	%r8, %rbx
	jae	.LBB98_103
# %bb.137:                              #   in Loop: Header=BB98_104 Depth=1
	movq	%rsi, %r8
	subq	%rdi, %r8
	addq	%r14, %rdi
	cmpq	%r8, %r14
	cmovaq	%rdi, %rsi
	jmp	.LBB98_103
.LBB98_138:
	movq	4640(%r10), %rsi
	cmpb	$0, 22(%rsp)                    # 1-byte Folded Reload
	je	.LBB98_140
# %bb.139:
	movq	5264(%r10), %rcx
	xorl	%eax, %eax
	subq	%rsi, %rcx
	cmpb	$0, 21(%r15)
	cmovneq	%rcx, %rax
	jmp	.LBB98_141
.LBB98_140:
	xorl	%eax, %eax
.LBB98_141:
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movl	%fs:4(%rcx), %r8d
	testq	%r8, %r8
	je	.LBB98_165
# %bb.142:
	movq	%rcx, %rdx
	movl	%fs:(%rdx), %edi
	movq	7712(%r10), %rcx
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_144
# %bb.143:
	xorl	%edx, %edx
	divq	%r8
	jmp	.LBB98_145
.LBB98_144:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%r8d
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_145:
	movq	%rax, %r8
	imulq	%rdi, %r8
	xorl	%r9d, %r9d
	cmpq	%rdi, %rdx
	cmovaq	%rdi, %rdx
	seta	%r9b
	addq	%rsi, %rdx
	addq	%rax, %r9
	addq	%r8, %rdx
	leaq	(%rdx,%r9), %rax
	cmpq	%rax, %rdx
	jae	.LBB98_148
# %bb.146:
	movq	824(%r15), %r8
	leaq	136(%r15), %rsi
	cmpq	$9, %r9
	jae	.LBB98_152
# %bb.147:
	xorl	%r14d, %r14d
	movq	%rdx, %rdi
	xorl	%ebx, %ebx
	jmp	.LBB98_160
.LBB98_148:
	xorl	%ebx, %ebx
	xorl	%r14d, %r14d
.LBB98_149:
	cmpb	$0, 22(%rsp)                    # 1-byte Folded Reload
	je	.LBB98_151
# %bb.150:
	movq	144(%r15), %rax
	movl	%r12d, %ecx
	shlq	$8, %rcx
	movq	%rbx, 208(%rax,%rcx)
	movq	144(%r15), %rax
	movq	%r14, 216(%rax,%rcx)
.LBB98_151:
	addq	$248, %rsp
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
.LBB98_152:
	.cfi_def_cfa_offset 304
	vpbroadcastq	%rcx, %zmm0
	cmpq	$33, %r9
	jae	.LBB98_154
# %bb.153:
	xorl	%r10d, %r10d
	movq	%rdx, %rdi
	xorl	%r14d, %r14d
	xorl	%ebx, %ebx
	jmp	.LBB98_157
.LBB98_154:
	vpbroadcastq	%rdx, %zmm1
	vpaddq	.LCPI98_4(%rip), %zmm1, %zmm1   # [0,1,2,3,4,5,6,7]
	vpbroadcastq	.LCPI98_6(%rip), %zmm21 # zmm21 = [8,8,8,8,8,8,8,8]
	vpbroadcastq	.LCPI98_7(%rip), %zmm22 # zmm22 = [16,16,16,16,16,16,16,16]
	vpbroadcastq	.LCPI98_8(%rip), %zmm23 # zmm23 = [24,24,24,24,24,24,24,24]
	vbroadcasti32x4	.LCPI98_10(%rip), %ymm25 # ymm25 = [0,8,16,24,0,8,16,24]
                                        # ymm25 = mem[0,1,2,3,0,1,2,3]
	vpmovsxbd	.LCPI98_14(%rip), %xmm6 # xmm6 = [0,8,16,24]
	vpbroadcastd	.LCPI98_11(%rip), %ymm8 # ymm8 = [1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823]
	vpbroadcastq	.LCPI98_5(%rip), %zmm24 # zmm24 = [32,32,32,32,32,32,32,32]
	movl	%r9d, %edi
	andl	$31, %edi
	movl	$32, %r11d
	movq	%r9, %r10
	vpxord	%xmm18, %xmm18, %xmm18
	vpxor	%xmm7, %xmm7, %xmm7
	vpxord	%xmm17, %xmm17, %xmm17
	vpxord	%xmm16, %xmm16, %xmm16
	vpxor	%xmm15, %xmm15, %xmm15
	vpxor	%xmm10, %xmm10, %xmm10
	vpxor	%xmm11, %xmm11, %xmm11
	vpxor	%xmm12, %xmm12, %xmm12
	vpxor	%xmm13, %xmm13, %xmm13
	cmovneq	%rdi, %r11
	xorl	%ebx, %ebx
	subq	%r11, %r10
	leaq	(%rdx,%r10), %rdi
	.p2align	4
.LBB98_155:                             # =>This Inner Loop Header: Depth=1
	leaq	(%rdx,%rbx), %r14
	vpxord	%xmm26, %xmm26, %xmm26
	vpxord	%xmm27, %xmm27, %xmm27
	vpxord	%xmm28, %xmm28, %xmm28
	vmovdqa64	%zmm15, %zmm14
	vmovdqa64	%zmm16, %zmm15
	vmovdqa64	%zmm17, %zmm16
	vmovdqa64	%zmm18, %zmm17
	vpaddq	%zmm21, %zmm1, %zmm18
	vpaddq	%zmm22, %zmm1, %zmm19
	vpaddq	%zmm23, %zmm1, %zmm20
	addq	$32, %rbx
	shlq	$5, %r14
	vmovdqu64	24(%r8,%r14), %zmm2
	vmovdqu64	152(%r8,%r14), %zmm3
	vmovdqu64	280(%r8,%r14), %zmm4
	vmovdqu64	408(%r8,%r14), %zmm9
	vmovdqu64	920(%r8,%r14), %zmm5
	vpermt2d	216(%r8,%r14), %zmm25, %zmm3
	vpermt2d	88(%r8,%r14), %zmm6, %zmm2
	vpermt2d	472(%r8,%r14), %zmm25, %zmm9
	vpermt2d	344(%r8,%r14), %zmm6, %zmm4
	vpermt2d	984(%r8,%r14), %zmm25, %zmm5
	vpblendd	$240, %ymm3, %ymm2, %ymm2       # ymm2 = ymm2[0,1,2,3],ymm3[4,5,6,7]
	vpblendd	$240, %ymm9, %ymm4, %ymm3       # ymm3 = ymm4[0,1,2,3],ymm9[4,5,6,7]
	vmovdqu64	664(%r8,%r14), %zmm4
	vmovdqu64	536(%r8,%r14), %zmm9
	vpermt2d	728(%r8,%r14), %zmm25, %zmm4
	vpermt2d	600(%r8,%r14), %zmm6, %zmm9
	vptestmd	%ymm2, %ymm2, %k4
	vptestmd	%ymm3, %ymm3, %k3
	vpmovzxdq	%ymm2, %zmm2            # zmm2 = ymm2[0],zero,ymm2[1],zero,ymm2[2],zero,ymm2[3],zero,ymm2[4],zero,ymm2[5],zero,ymm2[6],zero,ymm2[7],zero
	vpmovzxdq	%ymm3, %zmm3            # zmm3 = ymm3[0],zero,ymm3[1],zero,ymm3[2],zero,ymm3[3],zero,ymm3[4],zero,ymm3[5],zero,ymm3[6],zero,ymm3[7],zero
	kmovq	%k4, %k5
	vpsllq	$2, %zmm2, %zmm2
	vpsllq	$2, %zmm3, %zmm3
	vpblendd	$240, %ymm4, %ymm9, %ymm4       # ymm4 = ymm9[0,1,2,3],ymm4[4,5,6,7]
	vmovdqu64	792(%r8,%r14), %zmm9
	vpermt2d	856(%r8,%r14), %zmm6, %zmm9
	vptestmd	%ymm4, %ymm4, %k2
	vpmovzxdq	%ymm4, %zmm4            # zmm4 = ymm4[0],zero,ymm4[1],zero,ymm4[2],zero,ymm4[3],zero,ymm4[4],zero,ymm4[5],zero,ymm4[6],zero,ymm4[7],zero
	vpsllq	$2, %zmm4, %zmm4
	vpblendd	$240, %ymm5, %ymm9, %ymm5       # ymm5 = ymm9[0,1,2,3],ymm5[4,5,6,7]
	vpxor	%xmm9, %xmm9, %xmm9
	vpgatherdq	(%rsi,%ymm7,8), %zmm9 {%k5}
	kmovq	%k3, %k5
	vptestmd	%ymm5, %ymm5, %k1
	vpgatherdq	(%rsi,%ymm7,8), %zmm26 {%k5}
	kmovq	%k2, %k5
	vpmovzxdq	%ymm5, %zmm5            # zmm5 = ymm5[0],zero,ymm5[1],zero,ymm5[2],zero,ymm5[3],zero,ymm5[4],zero,ymm5[5],zero,ymm5[6],zero,ymm5[7],zero
	vpgatherdq	(%rsi,%ymm7,8), %zmm27 {%k5}
	kmovq	%k1, %k5
	vpaddq	%zmm2, %zmm9, %zmm2
	vpxor	%xmm9, %xmm9, %xmm9
	vpsllq	$2, %zmm5, %zmm5
	vpgatherdq	(%rsi,%ymm7,8), %zmm28 {%k5}
	kmovq	%k4, %k5
	vpaddq	%zmm3, %zmm26, %zmm3
	vpgatherqd	(,%zmm2), %ymm9 {%k5}
	kmovq	%k3, %k5
	vpxor	%xmm2, %xmm2, %xmm2
	vpaddq	%zmm4, %zmm27, %zmm4
	vpgatherqd	(,%zmm3), %ymm2 {%k5}
	kmovq	%k2, %k5
	vpxor	%xmm3, %xmm3, %xmm3
	vpgatherqd	(,%zmm4), %ymm3 {%k5}
	kmovq	%k1, %k5
	vpxor	%xmm4, %xmm4, %xmm4
	vpaddq	%zmm5, %zmm28, %zmm5
	vpgatherqd	(,%zmm5), %ymm4 {%k5}
	vpandd	%ymm8, %ymm9, %ymm5 {%k4} {z}
	vpcmpltuq	%zmm0, %zmm1, %k4
	vpaddq	%zmm24, %zmm1, %zmm1
	vpandd	%ymm8, %ymm2, %ymm2 {%k3} {z}
	vpmovzxdq	%ymm5, %zmm5            # zmm5 = ymm5[0],zero,ymm5[1],zero,ymm5[2],zero,ymm5[3],zero,ymm5[4],zero,ymm5[5],zero,ymm5[6],zero,ymm5[7],zero
	vpcmpltuq	%zmm0, %zmm18, %k3
	vpandd	%ymm8, %ymm3, %ymm3 {%k2} {z}
	vpmovzxdq	%ymm2, %zmm2            # zmm2 = ymm2[0],zero,ymm2[1],zero,ymm2[2],zero,ymm2[3],zero,ymm2[4],zero,ymm2[5],zero,ymm2[6],zero,ymm2[7],zero
	vpcmpltuq	%zmm0, %zmm19, %k2
	vpmovzxdq	%ymm3, %zmm3            # zmm3 = ymm3[0],zero,ymm3[1],zero,ymm3[2],zero,ymm3[3],zero,ymm3[4],zero,ymm3[5],zero,ymm3[6],zero,ymm3[7],zero
	vpandd	%ymm8, %ymm4, %ymm4 {%k1} {z}
	vpaddq	%zmm5, %zmm17, %zmm18
	vpcmpltuq	%zmm0, %zmm20, %k1
	vpaddq	%zmm5, %zmm10, %zmm10 {%k4}
	vpmovzxdq	%ymm4, %zmm4            # zmm4 = ymm4[0],zero,ymm4[1],zero,ymm4[2],zero,ymm4[3],zero,ymm4[4],zero,ymm4[5],zero,ymm4[6],zero,ymm4[7],zero
	vmovdqa64	%zmm17, %zmm18 {%k4}
	vpaddq	%zmm2, %zmm16, %zmm17
	vpaddq	%zmm2, %zmm11, %zmm11 {%k3}
	vmovdqa64	%zmm16, %zmm17 {%k3}
	vpaddq	%zmm3, %zmm15, %zmm16
	vpaddq	%zmm3, %zmm12, %zmm12 {%k2}
	vmovdqa64	%zmm15, %zmm16 {%k2}
	vpaddq	%zmm4, %zmm14, %zmm15
	vpaddq	%zmm4, %zmm13, %zmm13 {%k1}
	vmovdqa64	%zmm14, %zmm15 {%k1}
	cmpq	%rbx, %r10
	jne	.LBB98_155
# %bb.156:
	vpaddq	%zmm10, %zmm11, %zmm1
	vpaddq	%zmm12, %zmm13, %zmm2
	vpaddq	%zmm18, %zmm17, %zmm3
	vpaddq	%zmm1, %zmm2, %zmm1
	vextracti64x4	$1, %zmm1, %ymm2
	vpaddq	%zmm2, %zmm1, %zmm1
	vextracti128	$1, %ymm1, %xmm2
	vpaddq	%xmm2, %xmm1, %xmm1
	vpshufd	$238, %xmm1, %xmm2              # xmm2 = xmm1[2,3,2,3]
	vpaddq	%xmm2, %xmm1, %xmm1
	vpaddq	%zmm16, %zmm15, %zmm2
	vmovq	%xmm1, %rbx
	vpaddq	%zmm3, %zmm2, %zmm1
	vextracti64x4	$1, %zmm1, %ymm2
	vpaddq	%zmm2, %zmm1, %zmm1
	vextracti128	$1, %ymm1, %xmm2
	vpaddq	%xmm2, %xmm1, %xmm1
	vpshufd	$238, %xmm1, %xmm2              # xmm2 = xmm1[2,3,2,3]
	vpaddq	%xmm2, %xmm1, %xmm1
	vmovq	%xmm1, %r14
	cmpl	$9, %r11d
	jb	.LBB98_160
.LBB98_157:
	vpbroadcastq	%rdi, %zmm2
	vpaddq	.LCPI98_4(%rip), %zmm2, %zmm2   # [0,1,2,3,4,5,6,7]
	vbroadcasti128	.LCPI98_10(%rip), %ymm3 # ymm3 = [0,8,16,24,0,8,16,24]
                                        # ymm3 = mem[0,1,0,1]
	vpmovsxbd	.LCPI98_14(%rip), %xmm4 # xmm4 = [0,8,16,24]
	vpbroadcastd	.LCPI98_11(%rip), %ymm6 # ymm6 = [1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823]
	vpbroadcastq	.LCPI98_6(%rip), %zmm7  # zmm7 = [8,8,8,8,8,8,8,8]
	movl	%r9d, %r11d
	andl	$7, %r11d
	movl	$8, %r15d
	vmovq	%r14, %xmm8
	vmovq	%rbx, %xmm1
	vpxor	%xmm5, %xmm5, %xmm5
	cmovneq	%r11, %r15
	subq	%r15, %r9
	leaq	(%rdx,%r9), %rdi
	shlq	$5, %rdx
	subq	%r10, %r9
	addq	%r8, %rdx
	.p2align	4
.LBB98_158:                             # =>This Inner Loop Header: Depth=1
	movq	%r10, %r11
	shlq	$5, %r11
	vmovdqa64	%zmm8, %zmm9
	addq	$8, %r10
	addq	$-8, %r9
	vmovdqu64	24(%rdx,%r11), %zmm8
	vmovdqu64	152(%rdx,%r11), %zmm10
	vpermt2d	216(%rdx,%r11), %zmm3, %zmm10
	vpermt2d	88(%rdx,%r11), %zmm4, %zmm8
	vpblendd	$240, %ymm10, %ymm8, %ymm8      # ymm8 = ymm8[0,1,2,3],ymm10[4,5,6,7]
	vpxor	%xmm10, %xmm10, %xmm10
	vptestmd	%ymm8, %ymm8, %k1
	vpmovzxdq	%ymm8, %zmm8            # zmm8 = ymm8[0],zero,ymm8[1],zero,ymm8[2],zero,ymm8[3],zero,ymm8[4],zero,ymm8[5],zero,ymm8[6],zero,ymm8[7],zero
	kmovq	%k1, %k2
	vpsllq	$2, %zmm8, %zmm8
	vpgatherdq	(%rsi,%ymm5,8), %zmm10 {%k2}
	kmovq	%k1, %k2
	vpaddq	%zmm8, %zmm10, %zmm8
	vpxor	%xmm10, %xmm10, %xmm10
	vpgatherqd	(,%zmm8), %ymm10 {%k2}
	vpandd	%ymm6, %ymm10, %ymm8 {%k1} {z}
	vpcmpltuq	%zmm0, %zmm2, %k1
	vpaddq	%zmm7, %zmm2, %zmm2
	vpmovzxdq	%ymm8, %zmm8            # zmm8 = ymm8[0],zero,ymm8[1],zero,ymm8[2],zero,ymm8[3],zero,ymm8[4],zero,ymm8[5],zero,ymm8[6],zero,ymm8[7],zero
	vpaddq	%zmm8, %zmm1, %zmm1 {%k1}
	vpaddq	%zmm8, %zmm9, %zmm8
	vmovdqa64	%zmm9, %zmm8 {%k1}
	jne	.LBB98_158
# %bb.159:
	vextracti64x4	$1, %zmm8, %ymm0
	movq	40(%rsp), %r15                  # 8-byte Reload
	vpaddq	%zmm0, %zmm8, %zmm0
	vextracti128	$1, %ymm0, %xmm2
	vpaddq	%xmm2, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm2              # xmm2 = xmm0[2,3,2,3]
	vpaddq	%xmm2, %xmm0, %xmm0
	vmovq	%xmm0, %r14
	vextracti64x4	$1, %zmm1, %ymm0
	vpaddq	%zmm0, %zmm1, %zmm0
	vextracti128	$1, %ymm0, %xmm1
	vpaddq	%xmm1, %xmm0, %xmm0
	vpshufd	$238, %xmm0, %xmm1              # xmm1 = xmm0[2,3,2,3]
	vpaddq	%xmm1, %xmm0, %xmm0
	vmovq	%xmm0, %rbx
.LBB98_160:
	movq	%rdi, %rdx
	shlq	$5, %rdx
	leaq	24(%rdx,%r8), %rdx
	xorl	%r8d, %r8d
	jmp	.LBB98_163
	.p2align	4
.LBB98_161:                             #   in Loop: Header=BB98_163 Depth=1
	movq	(%rsi), %r10
	movl	(%r10,%r9,4), %r9d
	andl	$1073741823, %r9d               # imm = 0x3FFFFFFF
.LBB98_162:                             #   in Loop: Header=BB98_163 Depth=1
	cmpq	%rcx, %rdi
	movl	$0, %r10d
	cmovbq	%r9, %r10
	cmovbq	%r8, %r9
	incq	%rdi
	addq	$32, %rdx
	addq	%r10, %rbx
	addq	%r9, %r14
	cmpq	%rax, %rdi
	jae	.LBB98_149
.LBB98_163:                             # =>This Inner Loop Header: Depth=1
	movl	(%rdx), %r9d
	testq	%r9, %r9
	jne	.LBB98_161
# %bb.164:                              #   in Loop: Header=BB98_163 Depth=1
	xorl	%r9d, %r9d
	jmp	.LBB98_162
.LBB98_165:
	leaq	.L.str.2303(%rip), %rdi
	leaq	.L.str.2221(%rip), %rsi
	leaq	.L__PRETTY_FUNCTION__.range_part(%rip), %rcx
	movl	$3041, %edx                     # imm = 0xBE1
	vzeroupper
	callq	__assert_fail@PLT
.Lfunc_end98:
