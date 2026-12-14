	.att_syntax
	.file	"probe.c"
	.text
	.globl	use_fixed                       # -- Begin function use_fixed
	.prefalign	4, .Lfunc_end0, nop
	.type	use_fixed,@function
use_fixed:                              # @use_fixed
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	subq	$16, %rsp
	movlpd	%xmm0, -8(%rbp)
	movsd	-8(%rbp), %xmm0                 # xmm0 = mem[0],zero
	callq	fixed_callee@PLT
	addq	$16, %rsp
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end0:
	.size	use_fixed, .Lfunc_end0-use_fixed
	.cfi_endproc
                                        # -- End function
	.globl	use_var                         # -- Begin function use_var
	.prefalign	4, .Lfunc_end1, nop
	.type	use_var,@function
use_var:                                # @use_var
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	subq	$16, %rsp
	movlpd	%xmm0, -8(%rbp)
	movsd	-8(%rbp), %xmm0                 # xmm0 = mem[0],zero
	movl	$1, %edi
	movb	$1, %al
	callq	var_callee@PLT
	addq	$16, %rsp
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end1:
	.size	use_var, .Lfunc_end1-use_var
	.cfi_endproc
                                        # -- End function
	.globl	read_va                         # -- Begin function read_va
	.prefalign	4, .Lfunc_end2, nop
	.type	read_va,@function
read_va:                                # @read_va
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	subq	$128, %rsp
	testb	%al, %al
	je	.LBB2_5
# %bb.4:
	movaps	%xmm0, -176(%rbp)
	movaps	%xmm1, -160(%rbp)
	movaps	%xmm2, -144(%rbp)
	movaps	%xmm3, -128(%rbp)
	movaps	%xmm4, -112(%rbp)
	movaps	%xmm5, -96(%rbp)
	movaps	%xmm6, -80(%rbp)
	movaps	%xmm7, -64(%rbp)
.LBB2_5:
	movq	%r9, -184(%rbp)
	movq	%r8, -192(%rbp)
	movq	%rcx, -200(%rbp)
	movq	%rdx, -208(%rbp)
	movq	%rsi, -216(%rbp)
	movl	%edi, -4(%rbp)
	leaq	-32(%rbp), %rax
	leaq	-224(%rbp), %rcx
	movq	%rcx, 16(%rax)
	leaq	16(%rbp), %rcx
	movq	%rcx, 8(%rax)
	movl	$48, 4(%rax)
	movl	$8, (%rax)
	leaq	-32(%rbp), %rax
	movq	%rax, -248(%rbp)                # 8-byte Spill
	addq	$4, %rax
	movq	%rax, -240(%rbp)                # 8-byte Spill
	movl	-28(%rbp), %eax
	movl	%eax, -228(%rbp)                # 4-byte Spill
	cmpl	$160, %eax
	ja	.LBB2_2
# %bb.1:
	movq	-240(%rbp), %rcx                # 8-byte Reload
	movl	-228(%rbp), %edx                # 4-byte Reload
	movq	-248(%rbp), %rsi                # 8-byte Reload
	movslq	%edx, %rax
	addq	16(%rsi), %rax
	addl	$16, %edx
	movl	%edx, (%rcx)
	movq	%rax, -256(%rbp)                # 8-byte Spill
	jmp	.LBB2_3
.LBB2_2:
	movq	-248(%rbp), %rcx                # 8-byte Reload
	movq	8(%rcx), %rax
	movq	%rax, %rdx
	addq	$8, %rdx
	movq	%rdx, 8(%rcx)
	movq	%rax, -256(%rbp)                # 8-byte Spill
.LBB2_3:
	movq	-256(%rbp), %rax                # 8-byte Reload
	movq	(%rax), %rax
	movq	%rax, -40(%rbp)
	movl	-40(%rbp), %eax
	addq	$128, %rsp
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end2:
	.size	read_va, .Lfunc_end2-read_va
	.cfi_endproc
                                        # -- End function
	.globl	ret                             # -- Begin function ret
	.prefalign	4, .Lfunc_end3, nop
	.type	ret,@function
ret:                                    # @ret
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	movl	%edi, -12(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -8(%rbp)
	movl	-12(%rbp), %eax
	movl	%eax, -4(%rbp)
	movq	-8(%rbp), %rax
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end3:
	.size	ret, .Lfunc_end3-ret
	.cfi_endproc
                                        # -- End function
	.globl	use_v                           # -- Begin function use_v
	.prefalign	4, .Lfunc_end4, nop
	.type	use_v,@function
use_v:                                  # @use_v
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	subq	$16, %rsp
	movl	%edi, -4(%rbp)
	movl	-4(%rbp), %eax
                                        # kill: def $ax killed $ax killed $eax
	movw	%ax, -6(%rbp)
	movswl	-6(%rbp), %edi
	callq	takes_v@PLT
	addq	$16, %rsp
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end4:
	.size	use_v, .Lfunc_end4-use_v
	.cfi_endproc
                                        # -- End function
	.globl	callee_body                     # -- Begin function callee_body
	.prefalign	4, .Lfunc_end5, nop
	.type	callee_body,@function
callee_body:                            # @callee_body
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	movlpd	%xmm0, -8(%rbp)
	movl	-8(%rbp), %eax
	addl	-4(%rbp), %eax
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	retq
.Lfunc_end5:
	.size	callee_body, .Lfunc_end5-callee_body
	.cfi_endproc
                                        # -- End function
	.ident	"Ubuntu clang version 23.1.8 (++20261201074025+07d1eed783f3-1~exp1~20261201194036.104)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
	.addrsig_sym fixed_callee
	.addrsig_sym var_callee
	.addrsig_sym takes_v
