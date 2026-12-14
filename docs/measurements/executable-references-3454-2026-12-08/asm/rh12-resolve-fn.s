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
	subq	$168, %rsp
	.cfi_def_cfa_offset 224
	.cfi_offset %rbx, -56
	.cfi_offset %r12, -48
	.cfi_offset %r13, -40
	.cfi_offset %r14, -32
	.cfi_offset %r15, -24
	.cfi_offset %rbp, -16
	movq	%rdi, %r14
	movq	thread_context@GOTTPOFF(%rip), %rdi
	movl	%ecx, %r13d
	movl	%fs:4(%rdi), %ecx
	testl	%ecx, %ecx
	je	.LBB98_115
# %bb.1:
	movq	480(%rsi), %rax
	movzbl	(%rdx), %ebp
	movl	%fs:(%rdi), %edi
	vmovdqa	.L__const.executable_resolve.absolute_bounds(%rip), %xmm0
	movq	%rdx, %r10
	xorl	%edx, %edx
	leaq	64(%rsp), %r9
	movq	%rax, 104(%rsp)                 # 8-byte Spill
	movl	192(%r14), %eax
	movl	%ebp, %ebx
	xorb	$1, %bl
	decl	%eax
	divl	%ecx
                                        # kill: def $eax killed $eax def $rax
	movl	%eax, %ecx
	imull	%edi, %ecx
                                        # kill: def $edx killed $edx def $rdx
	cmpl	%edx, %edi
	vmovdqa	%xmm0, 64(%rsp)
	movq	%r8, (%rsp)
	movq	%r10, 16(%rsp)                  # 8-byte Spill
	movq	%rsi, 24(%rsp)                  # 8-byte Spill
	cmovbl	%edi, %edx
	adcl	$0, %eax
	leal	(%rcx,%rdx), %edi
	leal	1(%rcx,%rdx), %ecx
	movq	%r10, %rdx
	leal	1(%rax,%rdi), %eax
	movq	%r14, %rdi
	movl	%eax, %r8d
	callq	executable_resolve_symbols
	movq	24(%rsp), %r10                  # 8-byte Reload
	movq	64(%rsp), %rax
	leal	(%r13,%r13), %edx
	testl	%r13d, %r13d
	movb	%bpl, 13(%rsp)                  # 1-byte Spill
	movq	816(%r10), %rcx
	movq	%rax, (%rcx,%rdx,8)
	movq	72(%rsp), %rax
	movq	816(%r10), %rcx
	movq	%rax, 8(%rcx,%rdx,8)
	sete	%cl
	orb	%bl, %cl
	jne	.LBB98_4
# %bb.2:
	movq	144(%r10), %rcx
	movl	%r13d, %eax
	cmpl	$8, %r13d
	jae	.LBB98_6
# %bb.3:
	movq	16(%rsp), %rbp                  # 8-byte Reload
	movl	$1, %r9d
	xorl	%edx, %edx
	movl	$1, %r11d
	jmp	.LBB98_16
.LBB98_4:
	movq	368(%r10), %rax
	movq	400(%r10), %rcx
	movq	376(%r10), %rdi
	movl	$1, %r9d
	movq	%rax, 40(%rsp)                  # 8-byte Spill
	movq	%rcx, 48(%rsp)                  # 8-byte Spill
	testb	%bpl, %bpl
	je	.LBB98_8
# %bb.5:
	movq	16(%rsp), %rbp                  # 8-byte Reload
	movl	$1, %r11d
	jmp	.LBB98_19
.LBB98_6:
	movq	16(%rsp), %rbp                  # 8-byte Reload
	cmpl	$32, %r13d
	jae	.LBB98_9
# %bb.7:
	movl	$1, %r9d
	xorl	%edx, %edx
	movl	$1, %r11d
	jmp	.LBB98_13
.LBB98_8:
	movq	16(%rsp), %rbp                  # 8-byte Reload
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movl	$1, %r11d
	xorl	%eax, %eax
	jmp	.LBB98_20
.LBB98_9:
	vpmovsxbq	.LCPI98_9(%rip), %xmm0  # xmm0 = [1,0]
	vmovdqa64	.LCPI98_1(%rip), %zmm6  # zmm6 = [0,1,2,3,4,5,6,7]
	vpbroadcastq	.LCPI98_2(%rip), %zmm7  # zmm7 = [32,32,32,32,32,32,32,32]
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
.LBB98_10:                              # =>This Inner Loop Header: Depth=1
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
	jne	.LBB98_10
# %bb.11:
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
	vmovq	%xmm0, %r11
	cmpl	%eax, %edx
	je	.LBB98_18
# %bb.12:
	testb	$24, %al
	je	.LBB98_16
.LBB98_13:
	movq	%rdx, %rsi
	vpbroadcastq	%rsi, %zmm2
	vporq	.LCPI98_1(%rip), %zmm2, %zmm2
	vpbroadcastq	.LCPI98_3(%rip), %zmm3  # zmm3 = [8,8,8,8,8,8,8,8]
	movl	%eax, %edx
	andl	$-8, %edx
	vmovq	%r9, %xmm1
	vmovq	%r11, %xmm0
	subq	%rdx, %rsi
	.p2align	4
.LBB98_14:                              # =>This Inner Loop Header: Depth=1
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
	jne	.LBB98_14
# %bb.15:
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
	vmovq	%xmm0, %r11
	cmpl	%eax, %edx
	je	.LBB98_18
.LBB98_16:
	subq	%rdx, %rax
	shlq	$8, %rdx
	leaq	112(%rdx,%rcx), %rcx
	.p2align	4
.LBB98_17:                              # =>This Inner Loop Header: Depth=1
	addq	-8(%rcx), %r9
	addq	(%rcx), %r11
	addq	$256, %rcx                      # imm = 0x100
	decq	%rax
	jne	.LBB98_17
.LBB98_18:
	movq	368(%r10), %rax
	movq	376(%r10), %rdi
	movq	400(%r10), %rcx
	movq	%rax, 40(%rsp)                  # 8-byte Spill
	movq	%rcx, 48(%rsp)                  # 8-byte Spill
.LBB98_19:
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movq	792(%r10), %rax
.LBB98_20:
	movq	%rcx, %rdx
	movl	%fs:4(%rcx), %ecx
	testq	%rcx, %rcx
	je	.LBB98_115
# %bb.21:
	movl	%fs:(%rdx), %esi
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_23
# %bb.22:
	xorl	%edx, %edx
	divq	%rcx
	jmp	.LBB98_24
.LBB98_23:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%ecx
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_24:
	movq	%rax, %r8
	imulq	%rsi, %r8
	cmpq	%rdx, %rsi
	movq	%rdx, %rbx
	movq	%r14, 32(%rsp)                  # 8-byte Spill
	cmovbq	%rsi, %rbx
	addq	%r8, %rbx
	cmpq	%rdx, %rsi
	adcq	%rbx, %rax
	cmpq	%rax, %rbx
	jae	.LBB98_48
# %bb.25:
	addq	$6, 40(%rsp)                    # 8-byte Folded Spill
	movl	$1, %r15d
	movq	%r13, 88(%rsp)                  # 8-byte Spill
	movq	%rdi, 112(%rsp)                 # 8-byte Spill
	movq	%rax, 96(%rsp)                  # 8-byte Spill
	jmp	.LBB98_27
	.p2align	4
.LBB98_26:                              #   in Loop: Header=BB98_27 Depth=1
	incq	%rbx
	movl	$1, %r15d
	cmpq	96(%rsp), %rbx                  # 8-byte Folded Reload
	jae	.LBB98_47
.LBB98_27:                              # =>This Loop Header: Depth=1
                                        #     Child Loop BB98_30 Depth 2
                                        #     Child Loop BB98_36 Depth 2
	movq	72(%r10), %rax
	movq	(%rax,%rbx,8), %rax
	testq	%rax, %rax
	je	.LBB98_26
# %bb.28:                               #   in Loop: Header=BB98_27 Depth=1
	movq	120(%r14), %rcx
	movq	%rbx, %rdx
	shlq	$6, %rdx
	xorl	%r13d, %r13d
	movq	%rdx, 128(%rsp)                 # 8-byte Spill
                                        # kill: def $edx killed $edx killed $rdx def $rdx
	andl	$-64, %edx
	jmp	.LBB98_30
	.p2align	4
.LBB98_29:                              #   in Loop: Header=BB98_30 Depth=2
	xorl	%esi, %esi
	orq	%rsi, %r13
	blsrq	%rax, %rax
	je	.LBB98_33
.LBB98_30:                              #   Parent Loop BB98_27 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	xorl	%esi, %esi
	tzcntq	%rax, %rsi
	leaq	(%rsi,%rdx), %rdi
	cmpl	$0, (%rcx,%rdi,4)
	jne	.LBB98_29
# %bb.31:                               #   in Loop: Header=BB98_30 Depth=2
	movq	152(%r14), %r8
	cmpb	$7, (%r8,%rdi)
	je	.LBB98_29
# %bb.32:                               #   in Loop: Header=BB98_30 Depth=2
	shlxq	%rsi, %r15, %rsi
	orq	%rsi, %r13
	blsrq	%rax, %rax
	jne	.LBB98_30
	.p2align	4
.LBB98_33:                              #   in Loop: Header=BB98_27 Depth=1
	testq	%r13, %r13
	je	.LBB98_26
# %bb.34:                               #   in Loop: Header=BB98_27 Depth=1
	movq	40(%rsp), %rcx                  # 8-byte Reload
	leaq	(%r9,%r9,2), %rax
	vpxor	%xmm0, %xmm0, %xmm0
	vmovdqa	%xmm0, 144(%rsp)
	movw	$0, 160(%rsp)
	movq	%rbx, 120(%rsp)                 # 8-byte Spill
	leaq	(%rcx,%rax,8), %rsi
	jmp	.LBB98_36
	.p2align	4
.LBB98_35:                              #   in Loop: Header=BB98_36 Depth=2
	movq	168(%r14), %rax
	movq	16(%rsp), %rbp                  # 8-byte Reload
	leaq	1(%r11,%rdi), %r11
	addq	$24, %rsi
	movl	%r9d, (%rax,%r12,4)
	incq	%r9
	blsrq	%r13, %r13
	je	.LBB98_26
.LBB98_36:                              #   Parent Loop BB98_27 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movq	152(%r10), %rdx
	movq	128(%rsp), %rax                 # 8-byte Reload
	xorl	%ecx, %ecx
	tzcntq	%r13, %rcx
	movq	%r9, 56(%rsp)                   # 8-byte Spill
	movq	%rsi, 136(%rsp)                 # 8-byte Spill
	movq	(%rdx,%rbx,8), %rdx
	addq	%rcx, %rax
	btq	%rcx, %rdx
	jae	.LBB98_38
# %bb.37:                               #   in Loop: Header=BB98_36 Depth=2
	movq	184(%r14), %rdx
	movq	160(%r14), %rcx
	movl	%eax, %r12d
	movq	104(%rsp), %rsi                 # 8-byte Reload
	movl	(%rdx,%r12,4), %eax
	movl	1200(%rbp), %edx
	movl	(%rcx,%r12,4), %ecx
	subl	%eax, %edx
	subq	976(%rbp), %rax
	leal	-6(%rdx,%rcx,8), %ecx
	movw	$9727, (%rsi,%rax)              # imm = 0x25FF
	movl	%ecx, 2(%rsi,%rax)
	movw	$-28570, 6(%rsi,%rax)           # imm = 0x9066
	jmp	.LBB98_39
	.p2align	4
.LBB98_38:                              #   in Loop: Header=BB98_36 Depth=2
	xorl	%ecx, %ecx
	subl	8(%rbp), %ecx
	movq	184(%r14), %rdx
	movl	%eax, %r12d
	movl	%ecx, (%rdx,%r12,4)
.LBB98_39:                              #   in Loop: Header=BB98_36 Depth=2
	movq	152(%r14), %rax
	movq	112(%r14), %rcx
	movq	48(%rsp), %rsi                  # 8-byte Reload
	movq	8(%r14), %rdx
	movq	%r11, %rbp
	movzbl	(%rax,%r12), %ebx
	movl	(%rcx,%r12,4), %eax
	movq	(%r14), %rcx
	leaq	(%rsi,%r11), %r15
	movq	%r15, %rdi
	movl	(%rdx,%rax,4), %r14d
	movq	(%rcx,%rax,8), %rsi
	cmpl	$5, %ebx
	sete	15(%rsp)                        # 1-byte Folded Spill
	cmpl	$2, %ebx
	sete	14(%rsp)                        # 1-byte Folded Spill
	movq	%r14, %rdx
	vzeroupper
	callq	memcpy@PLT
	movq	%r14, %rdi
	movb	$0, (%r14,%r15)
	movq	32(%rsp), %r14                  # 8-byte Reload
	movl	$1, %esi
	movl	$160, %r8d
	movq	%rbp, %r11
	movq	144(%r14), %rax
	movzbl	(%rax,%r12), %eax
	movl	%eax, %edx
	andl	$15, %edx
	movl	%eax, %ecx
	andl	$48, %ecx
	cmpl	$5, %edx
	cmovel	%esi, %edx
	movq	136(%rsp), %rsi                 # 8-byte Reload
	cmpl	$48, %ecx
	cmovel	%r8d, %ecx
	shrb	$6, %al
	orl	%edx, %ecx
	movl	%r11d, -6(%rsi)
	movb	%cl, -2(%rsi)
	movb	%al, -1(%rsi)
	vmovdqa	144(%rsp), %xmm0
	vmovdqu	%xmm0, (%rsi)
	movzwl	160(%rsp), %eax
	movw	%ax, 16(%rsi)
	cmpl	$5, %ebx
	je	.LBB98_41
# %bb.40:                               #   in Loop: Header=BB98_36 Depth=2
	cmpl	$2, %ebx
	jne	.LBB98_42
.LBB98_41:                              #   in Loop: Header=BB98_36 Depth=2
	movq	176(%r14), %rax
	movzwl	(%rax,%r12,2), %eax
	jmp	.LBB98_43
	.p2align	4
.LBB98_42:                              #   in Loop: Header=BB98_36 Depth=2
	xorl	%eax, %eax
.LBB98_43:                              #   in Loop: Header=BB98_36 Depth=2
	movq	24(%rsp), %r10                  # 8-byte Reload
	movq	56(%rsp), %r9                   # 8-byte Reload
	movq	112(%rsp), %rdx                 # 8-byte Reload
	movq	120(%rsp), %rbx                 # 8-byte Reload
	movzwl	%ax, %ecx
	movw	$1, %ax
	cmpl	%ecx, 176(%r10)
	jbe	.LBB98_45
# %bb.44:                               #   in Loop: Header=BB98_36 Depth=2
	movq	184(%r10), %rax
	movzwl	(%rax,%rcx,2), %eax
	cmpw	$1, %ax
	adcl	$0, %eax
.LBB98_45:                              #   in Loop: Header=BB98_36 Depth=2
	testq	%rdx, %rdx
	je	.LBB98_35
# %bb.46:                               #   in Loop: Header=BB98_36 Depth=2
	movzbl	14(%rsp), %ecx                  # 1-byte Folded Reload
	orb	15(%rsp), %cl                   # 1-byte Folded Reload
	movl	$0, %ecx
	cmovel	%ecx, %eax
	movw	%ax, (%rdx,%r9,2)
	jmp	.LBB98_35
.LBB98_47:
	movq	thread_context@GOTTPOFF(%rip), %rax
	movq	88(%rsp), %r13                  # 8-byte Reload
	movl	%fs:4(%rax), %ecx
	testl	%ecx, %ecx
	je	.LBB98_115
.LBB98_48:
	movq	thread_context@GOTTPOFF(%rip), %rdx
	movq	7976(%rbp), %rax
	movl	%ecx, %esi
	movl	%fs:(%rdx), %ecx
	decq	%rax
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_50
# %bb.49:
	xorl	%edx, %edx
	divq	%rsi
	jmp	.LBB98_51
.LBB98_50:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%esi
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_51:
	movq	%rax, %rsi
	imulq	%rcx, %rsi
	cmpq	%rdx, %rcx
	cmovbq	%rcx, %rdx
	leaq	1(%rdx,%rsi), %rcx
	adcq	%rcx, %rax
	cmpq	%rax, %rcx
	jae	.LBB98_88
# %bb.52:
	leaq	link_fixup_kinds(%rip), %rdx
	jmp	.LBB98_55
	.p2align	4
.LBB98_53:                              #   in Loop: Header=BB98_55 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
.LBB98_54:                              #   in Loop: Header=BB98_55 Depth=1
	movq	848(%r10), %rdi
	movq	%rsi, (%rdi,%rcx,8)
	incq	%rcx
	cmpq	%rax, %rcx
	jae	.LBB98_88
.LBB98_55:                              # =>This Loop Header: Depth=1
                                        #     Child Loop BB98_58 Depth 2
                                        #     Child Loop BB98_70 Depth 2
	movq	824(%r10), %r9
	movq	7952(%rbp), %r8
	movq	%rcx, %rsi
	shlq	$18, %rsi
	xorl	%edi, %edi
	testq	%r8, %r8
	je	.LBB98_60
# %bb.56:                               #   in Loop: Header=BB98_55 Depth=1
	movq	%r8, %r10
	jmp	.LBB98_58
	.p2align	4
.LBB98_57:                              #   in Loop: Header=BB98_58 Depth=2
	leaq	1(%r11,%rdi), %rdi
	cmpq	%r10, %rdi
	jae	.LBB98_60
.LBB98_58:                              #   Parent Loop BB98_55 Depth=1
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
	jbe	.LBB98_57
# %bb.59:                               #   in Loop: Header=BB98_58 Depth=2
	movq	%rbx, %r10
	cmpq	%r10, %rdi
	jb	.LBB98_58
.LBB98_60:                              #   in Loop: Header=BB98_55 Depth=1
	cmpq	%r8, %rdi
	jae	.LBB98_53
# %bb.61:                               #   in Loop: Header=BB98_55 Depth=1
	shlq	$5, %rdi
	movq	32(%rsp), %r14                  # 8-byte Reload
	movl	24(%r9,%rdi), %r10d
	testq	%r10, %r10
	je	.LBB98_53
# %bb.62:                               #   in Loop: Header=BB98_55 Depth=1
	addq	%rdi, %r9
	movq	%rsi, %r8
	movq	(%r9), %rdi
	subq	%rdi, %r8
	jbe	.LBB98_53
# %bb.63:                               #   in Loop: Header=BB98_55 Depth=1
	movq	8(%r9), %r9
	cmpq	$262144, %r9                    # imm = 0x40000
	ja	.LBB98_67
# %bb.64:                               #   in Loop: Header=BB98_55 Depth=1
	movq	24(%rsp), %r10                  # 8-byte Reload
	addq	%rdi, %r9
	movq	%r9, %rsi
	jmp	.LBB98_54
.LBB98_67:                              #   in Loop: Header=BB98_55 Depth=1
	movq	80(%r14), %r9
	movq	88(%r14), %r11
	movl	(%r9,%r10,4), %ebx
	movl	(%r11,%r10,4), %r10d
	movq	200(%r14), %r9
	addl	%ebx, %r10d
	cmpl	%r10d, %ebx
	jae	.LBB98_77
# %bb.68:                               #   in Loop: Header=BB98_55 Depth=1
	movl	%ebx, %r11d
	movl	%r10d, %ebp
	jmp	.LBB98_70
	.p2align	4
.LBB98_69:                              #   in Loop: Header=BB98_70 Depth=2
	movl	%r15d, %ebp
	cmpl	%ebp, %r11d
	jae	.LBB98_72
.LBB98_70:                              #   Parent Loop BB98_55 Depth=1
                                        # =>  This Inner Loop Header: Depth=2
	movl	%ebp, %r14d
	subl	%r11d, %r14d
	shrl	%r14d
	leal	(%r14,%r11), %r15d
	movl	(%r9,%r15,4), %r12d
	cmpq	%r12, %r8
	jbe	.LBB98_69
# %bb.71:                               #   in Loop: Header=BB98_70 Depth=2
	leal	1(%r14,%r11), %r11d
	cmpl	%ebp, %r11d
	jb	.LBB98_70
.LBB98_72:                              #   in Loop: Header=BB98_55 Depth=1
	cmpl	%ebx, %r11d
	jbe	.LBB98_79
# %bb.73:                               #   in Loop: Header=BB98_55 Depth=1
	movq	32(%rsp), %r14                  # 8-byte Reload
	leal	-1(%r11), %ebx
	movq	224(%r14), %r14
	movzbl	(%r14,%rbx), %r14d
	movl	(%r9,%rbx,4), %ebx
	movl	%r14d, %ebp
	andb	$126, %bpl
	cmpb	$14, %bpl
	jne	.LBB98_80
# %bb.74:                               #   in Loop: Header=BB98_55 Depth=1
	cmpl	%r10d, %r11d
	jae	.LBB98_76
# %bb.75:                               #   in Loop: Header=BB98_55 Depth=1
	movl	%r11d, %r14d
	movl	(%r9,%r14,4), %ebp
	cmpl	%ebx, %ebp
	cmoval	%ebp, %ebx
.LBB98_76:                              #   in Loop: Header=BB98_55 Depth=1
	movq	16(%rsp), %rbp                  # 8-byte Reload
	addq	$4, %rbx
	jmp	.LBB98_81
.LBB98_77:                              #   in Loop: Header=BB98_55 Depth=1
	movl	%ebx, %r11d
	cmpl	%r10d, %r11d
	jae	.LBB98_53
	jmp	.LBB98_82
.LBB98_79:                              #   in Loop: Header=BB98_55 Depth=1
	movq	16(%rsp), %rbp                  # 8-byte Reload
	movq	32(%rsp), %r14                  # 8-byte Reload
	cmpl	%r10d, %r11d
	jb	.LBB98_82
	jmp	.LBB98_53
.LBB98_80:                              #   in Loop: Header=BB98_55 Depth=1
	andl	$127, %r14d
	movq	16(%rsp), %rbp                  # 8-byte Reload
	shll	$4, %r14d
	movzbl	8(%r14,%rdx), %r14d
	addq	%r14, %rbx
.LBB98_81:                              #   in Loop: Header=BB98_55 Depth=1
	leaq	(%rbx,%rdi), %r14
	cmpq	%r8, %rbx
	cmovaq	%r14, %rsi
	movq	32(%rsp), %r14                  # 8-byte Reload
	cmpl	%r10d, %r11d
	jae	.LBB98_53
.LBB98_82:                              #   in Loop: Header=BB98_55 Depth=1
	movq	224(%r14), %rbx
	movl	%r11d, %r12d
	movzbl	(%rbx,%r12), %r15d
	movl	(%r9,%r12,4), %ebx
	movl	%r15d, %r14d
	andl	$127, %r14d
	andb	$126, %r15b
	cmpb	$14, %r15b
	jne	.LBB98_86
# %bb.83:                               #   in Loop: Header=BB98_55 Depth=1
	xorl	%r15d, %r15d
	cmpb	$14, %r14b
	movq	%rbx, %r14
	sete	%bpl
	incl	%r11d
	cmpl	%r10d, %r11d
	jae	.LBB98_85
# %bb.84:                               #   in Loop: Header=BB98_55 Depth=1
	movl	%r11d, %r10d
	movl	(%r9,%r10,4), %r14d
	cmpl	%ebx, %r14d
	cmovbel	%ebx, %r14d
.LBB98_85:                              #   in Loop: Header=BB98_55 Depth=1
	movb	%bpl, %r15b
	movq	16(%rsp), %rbp                  # 8-byte Reload
	movl	$0, %r9d
	addq	$3, %r15
	cmpq	%rbx, %r15
	cmovbeq	%r15, %r9
	addq	$4, %r14
	movq	24(%rsp), %r10                  # 8-byte Reload
	subq	%r9, %rbx
	cmpq	%r8, %rbx
	jae	.LBB98_54
	jmp	.LBB98_87
.LBB98_86:                              #   in Loop: Header=BB98_55 Depth=1
	xorl	%r10d, %r10d
	cmpb	$2, %r15b
	movl	$0, %r9d
	sete	%r10b
	addl	%r10d, %r10d
	cmpq	%rbx, %r10
	cmovbeq	%r10, %r9
	shll	$4, %r14d
	movzbl	8(%r14,%rdx), %r14d
	addq	%rbx, %r14
	movq	24(%rsp), %r10                  # 8-byte Reload
	subq	%r9, %rbx
	cmpq	%r8, %rbx
	jae	.LBB98_54
.LBB98_87:                              #   in Loop: Header=BB98_55 Depth=1
	movq	%rsi, %r8
	subq	%rdi, %r8
	addq	%r14, %rdi
	cmpq	%r8, %r14
	cmovaq	%rdi, %rsi
	jmp	.LBB98_54
.LBB98_88:
	movq	4640(%rbp), %rsi
	cmpb	$0, 13(%rsp)                    # 1-byte Folded Reload
	je	.LBB98_90
# %bb.89:
	movq	5264(%rbp), %rcx
	xorl	%eax, %eax
	subq	%rsi, %rcx
	cmpb	$0, 21(%r10)
	cmovneq	%rcx, %rax
	jmp	.LBB98_91
.LBB98_90:
	xorl	%eax, %eax
.LBB98_91:
	movq	thread_context@GOTTPOFF(%rip), %rcx
	movl	%fs:4(%rcx), %r8d
	testq	%r8, %r8
	je	.LBB98_115
# %bb.92:
	movq	%rcx, %rdx
	movl	%fs:(%rdx), %edi
	movq	7712(%rbp), %rcx
	movq	%rax, %rdx
	shrq	$32, %rdx
	je	.LBB98_94
# %bb.93:
	xorl	%edx, %edx
	divq	%r8
	jmp	.LBB98_95
.LBB98_94:
                                        # kill: def $eax killed $eax killed $rax
	xorl	%edx, %edx
	divl	%r8d
                                        # kill: def $edx killed $edx def $rdx
                                        # kill: def $eax killed $eax def $rax
.LBB98_95:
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
	jae	.LBB98_98
# %bb.96:
	movq	824(%r10), %r8
	leaq	136(%r10), %rsi
	cmpq	$9, %r9
	jae	.LBB98_102
# %bb.97:
	xorl	%r14d, %r14d
	movq	%rdx, %rdi
	xorl	%ebx, %ebx
	jmp	.LBB98_110
.LBB98_98:
	xorl	%ebx, %ebx
	xorl	%r14d, %r14d
.LBB98_99:
	cmpb	$0, 13(%rsp)                    # 1-byte Folded Reload
	je	.LBB98_101
# %bb.100:
	movq	24(%rsp), %rdx                  # 8-byte Reload
	movl	%r13d, %ecx
	shlq	$8, %rcx
	movq	144(%rdx), %rax
	movq	%rbx, 208(%rax,%rcx)
	movq	144(%rdx), %rax
	movq	%r14, 216(%rax,%rcx)
.LBB98_101:
	addq	$168, %rsp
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
.LBB98_102:
	.cfi_def_cfa_offset 224
	vpbroadcastq	%rcx, %zmm0
	cmpq	$33, %r9
	jae	.LBB98_104
# %bb.103:
	xorl	%r10d, %r10d
	movq	%rdx, %rdi
	xorl	%r14d, %r14d
	xorl	%ebx, %ebx
	jmp	.LBB98_107
.LBB98_104:
	vpbroadcastq	%rdx, %zmm1
	vpaddq	.LCPI98_1(%rip), %zmm1, %zmm1   # [0,1,2,3,4,5,6,7]
	vpbroadcastq	.LCPI98_3(%rip), %zmm21 # zmm21 = [8,8,8,8,8,8,8,8]
	vpbroadcastq	.LCPI98_4(%rip), %zmm22 # zmm22 = [16,16,16,16,16,16,16,16]
	vpbroadcastq	.LCPI98_5(%rip), %zmm23 # zmm23 = [24,24,24,24,24,24,24,24]
	vbroadcasti32x4	.LCPI98_7(%rip), %ymm25 # ymm25 = [0,8,16,24,0,8,16,24]
                                        # ymm25 = mem[0,1,2,3,0,1,2,3]
	vpmovsxbd	.LCPI98_10(%rip), %xmm6 # xmm6 = [0,8,16,24]
	vpbroadcastd	.LCPI98_8(%rip), %ymm8  # ymm8 = [1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823]
	vpbroadcastq	.LCPI98_2(%rip), %zmm24 # zmm24 = [32,32,32,32,32,32,32,32]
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
.LBB98_105:                             # =>This Inner Loop Header: Depth=1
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
	jne	.LBB98_105
# %bb.106:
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
	jb	.LBB98_110
.LBB98_107:
	vpbroadcastq	%rdi, %zmm2
	vpaddq	.LCPI98_1(%rip), %zmm2, %zmm2   # [0,1,2,3,4,5,6,7]
	vbroadcasti128	.LCPI98_7(%rip), %ymm3  # ymm3 = [0,8,16,24,0,8,16,24]
                                        # ymm3 = mem[0,1,0,1]
	vpmovsxbd	.LCPI98_10(%rip), %xmm4 # xmm4 = [0,8,16,24]
	vpbroadcastd	.LCPI98_8(%rip), %ymm6  # ymm6 = [1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823,1073741823]
	vpbroadcastq	.LCPI98_3(%rip), %zmm7  # zmm7 = [8,8,8,8,8,8,8,8]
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
.LBB98_108:                             # =>This Inner Loop Header: Depth=1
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
	jne	.LBB98_108
# %bb.109:
	vextracti64x4	$1, %zmm8, %ymm0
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
.LBB98_110:
	movq	%rdi, %rdx
	shlq	$5, %rdx
	leaq	24(%rdx,%r8), %rdx
	xorl	%r8d, %r8d
	jmp	.LBB98_113
	.p2align	4
.LBB98_111:                             #   in Loop: Header=BB98_113 Depth=1
	movq	(%rsi), %r10
	movl	(%r10,%r9,4), %r9d
	andl	$1073741823, %r9d               # imm = 0x3FFFFFFF
.LBB98_112:                             #   in Loop: Header=BB98_113 Depth=1
	cmpq	%rcx, %rdi
	movl	$0, %r10d
	cmovbq	%r9, %r10
	cmovbq	%r8, %r9
	incq	%rdi
	addq	$32, %rdx
	addq	%r10, %rbx
	addq	%r9, %r14
	cmpq	%rax, %rdi
	jae	.LBB98_99
.LBB98_113:                             # =>This Inner Loop Header: Depth=1
	movl	(%rdx), %r9d
	testq	%r9, %r9
	jne	.LBB98_111
# %bb.114:                              #   in Loop: Header=BB98_113 Depth=1
	xorl	%r9d, %r9d
	jmp	.LBB98_112
.LBB98_115:
	leaq	.L.str.2303(%rip), %rdi
	leaq	.L.str.2221(%rip), %rsi
	leaq	.L__PRETTY_FUNCTION__.range_part(%rip), %rcx
	movl	$3041, %edx                     # imm = 0xBE1
	vzeroupper
	callq	__assert_fail@PLT
.Lfunc_end98:
