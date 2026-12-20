# clang 23.1.7 -O3 -g -march=znver5 -fno-strict-aliasing -fno-stack-protector (origin/main @ 9bd9f8e9945c72db6929cae1dd58139028408736)
# Clean 64B loop (0x4cf740..0x4cf919), dense tail (0x4cfb12..0x4cfb55), split-op rewind (0x4cfb56..0x4cfb62)

build/census-5221/stock-znver5:	file format elf64-x86-64

Disassembly of section .text:

00000000004cf5c0 <wf_lex_tile_core>:
  4cf5c0:      	pushq	%rbp
  4cf5c1:      	pushq	%r15
  4cf5c3:      	pushq	%r14
  4cf5c5:      	pushq	%r13
  4cf737:      	nopw	(%rax,%rax)
  4cf740:      	vmovdqu64	(%r14,%rbp), %zmm0
  4cf747:      	vmovdqa64	%zmm5, %zmm1
  4cf74d:      	prefetcht0	0x400(%r14,%rbp)
  4cf756:      	vpermt2b	%zmm6, %zmm0, %zmm1
  4cf75c:      	vpternlogq	$0xf8, %zmm7, %zmm0, %zmm1 # zmm1 = zmm1 | (zmm0 & zmm7)
  4cf763:      	vptestnmb	%zmm1, %zmm1, %k0
  4cf769:      	vpcmpltub	%zmm8, %zmm1, %k1
  4cf770:      	kmovq	%k0, %r8
  4cf775:      	kmovq	%k1, %rcx
  4cf77a:      	andnq	%rcx, %r8, %r11
  4cf77f:      	cmpq	$-0x1, %r11
  4cf783:      	je	0x4cf91e <wf_lex_tile_core+0x35e>
  4cf789:      	movq	%r11, %rcx
  4cf78c:      	notq	%rcx
  4cf78f:      	xorl	%esi, %esi
  4cf791:      	vpmovb2m	%zmm1, %k0
  4cf797:      	movl	%eax, %r9d
  4cf79a:      	leaq	(%r14,%rbp), %r10
  4cf79e:      	movq	%r15, %r13
  4cf7a1:      	tzcntq	%rcx, %rcx
  4cf7a6:      	testl	%ebx, %ebx
  4cf7a8:      	kmovq	%k0, %r12
  4cf7ad:      	cmovel	%ebx, %ecx
  4cf7b0:      	setne	%sil
  4cf7b4:      	subl	%esi, %r9d
  4cf7b7:      	leal	(%rcx,%rbx), %edi
  4cf7ba:      	movq	$-0x1, %rsi
  4cf7c1:      	movb	%dil, (%r15,%r9)
  4cf7c5:      	shlxq	%rcx, %rsi, %r15
  4cf7ca:      	xorl	%r9d, %r9d
  4cf7cd:      	testq	%r12, %r12
  4cf7d0:      	jne	0x4cf944 <wf_lex_tile_core+0x384>
  4cf7d6:      	vmovdqu64	0x1(%r10), %zmm3
  4cf7e0:      	vmovdqa64	%zmm9, %zmm2
  4cf7e6:      	vpermt2b	%zmm10, %zmm0, %zmm2
  4cf7ec:      	kmovq	%rsi, %k1
  4cf7f1:      	orq	%r11, %r8
  4cf7f4:      	andnq	%r15, %r8, %r8
  4cf7f9:      	andq	%r11, %r15
  4cf7fc:      	leaq	(%r15,%r15), %rcx
  4cf800:      	movq	%r15, %rdi
  4cf803:      	shrq	%rdi
  4cf806:      	andnq	%r15, %rcx, %rcx
  4cf80b:      	andnq	%r15, %rdi, %rdi
  4cf810:      	orq	%r8, %rcx
  4cf813:      	orq	%r8, %rdi
  4cf816:      	vpminub	%zmm11, %zmm3, %zmm4
  4cf81c:      	vpermi2b	%zmm13, %zmm12, %zmm4
  4cf822:      	vptestmb	%zmm2, %zmm4, %k1 {%k1}
  4cf828:      	vpandq	%zmm14, %zmm1, %zmm2
  4cf82e:      	vpaddb	%zmm1, %zmm3, %zmm1
  4cf834:      	vpermi2b	%zmm16, %zmm15, %zmm1
  4cf83a:      	kmovq	%k1, %rsi
  4cf83f:      	leaq	(%rsi,%rsi), %r8
  4cf843:      	testq	%rsi, %r8
  4cf846:      	jne	0x4cfa94 <wf_lex_tile_core+0x4d4>
  4cf84c:      	vmovdqu8	%zmm1, %zmm2 {%k1}
  4cf852:      	andnq	%rcx, %r8, %r12
  4cf857:      	andnq	%rdi, %rsi, %rdi
  4cf85c:      	kmovq	%r12, %k1
  4cf861:      	movq	0x38(%rsp), %r8
  4cf866:      	movq	0x28(%rsp), %r10
  4cf86b:      	popcntq	%r12, %rcx
  4cf870:      	movq	%r13, %r15
  4cf873:      	vpxor	%xmm0, %xmm0, %xmm0
  4cf877:      	vpcompressb	%zmm17, %zmm0 {%k1} {z}
  4cf87d:      	kmovq	%rdi, %k1
  4cf882:      	movl	%eax, %edi
  4cf884:      	vpxor	%xmm1, %xmm1, %xmm1
  4cf888:      	vpcompressb	%zmm18, %zmm1 {%k1} {z}
  4cf88e:      	vpermb	%zmm2, %zmm0, %zmm2
  4cf894:      	vpmovzxbd	%xmm0, %zmm4    # zmm4 = xmm0[0],zero,zero,zero,xmm0[1],zero,zero,zero,xmm0[2],zero,zero,zero,xmm0[3],zero,zero,zero,xmm0[4],zero,zero,zero,xmm0[5],zero,zero,zero,xmm0[6],zero,zero,zero,xmm0[7],zero,zero,zero,xmm0[8],zero,zero,zero,xmm0[9],zero,zero,zero,xmm0[10],zero,zero,zero,xmm0[11],zero,zero,zero,xmm0[12],zero,zero,zero,xmm0[13],zero,zero,zero,xmm0[14],zero,zero,zero,xmm0[15],zero,zero,zero
  4cf89a:      	vpsubb	%zmm0, %zmm1, %zmm3
  4cf8a0:      	vpbroadcastd	%ebp, %zmm1
  4cf8a6:      	vmovdqu64	%zmm2, (%r8,%rdi)
  4cf8ad:      	vmovdqu64	%zmm3, (%r13,%rdi)
  4cf8b5:      	vpaddd	%zmm4, %zmm1, %zmm2
  4cf8bb:      	vextracti128	$0x1, %ymm0, %xmm3
  4cf8c1:      	vmovdqu64	%zmm2, (%r10,%rdi,4)
  4cf8c8:      	vpmovzxbd	%xmm3, %zmm2    # zmm2 = xmm3[0],zero,zero,zero,xmm3[1],zero,zero,zero,xmm3[2],zero,zero,zero,xmm3[3],zero,zero,zero,xmm3[4],zero,zero,zero,xmm3[5],zero,zero,zero,xmm3[6],zero,zero,zero,xmm3[7],zero,zero,zero,xmm3[8],zero,zero,zero,xmm3[9],zero,zero,zero,xmm3[10],zero,zero,zero,xmm3[11],zero,zero,zero,xmm3[12],zero,zero,zero,xmm3[13],zero,zero,zero,xmm3[14],zero,zero,zero,xmm3[15],zero,zero,zero
  4cf8ce:      	vpaddd	%zmm2, %zmm1, %zmm2
  4cf8d4:      	vmovdqu64	%zmm2, 0x40(%r10,%rdi,4)
  4cf8dc:      	cmpq	$0x21, %rcx
  4cf8e0:      	jae	0x4cfb12 <wf_lex_tile_core+0x552>
  4cf8e6:      	addl	%ecx, %eax
  4cf8e8:      	testl	%r9d, %r9d
  4cf8eb:      	jne	0x4cfdbc <wf_lex_tile_core+0x7fc>
  4cf8f1:      	testq	%rsi, %rsi
  4cf8f4:      	js	0x4cfb56 <wf_lex_tile_core+0x596>
  4cf8fa:      	notq	%r11
  4cf8fd:      	addq	$0x40, %rbp
  4cf901:      	lzcntq	%r11, %rbx
  4cf906:      	cmpq	0x10(%rsp), %rbp
  4cf90b:      	jae	0x4d0207 <wf_lex_tile_core+0xc47>
  4cf911:      	cmpl	%edx, %eax
  4cf913:      	jb	0x4cf740 <wf_lex_tile_core+0x180>
  4cf919:      	jmp	0x4d0207 <wf_lex_tile_core+0xc47>
  4cf91e:      	testl	%ebx, %ebx
  4cf920:      	je	0x4cfbd6 <wf_lex_tile_core+0x616>
  4cf926:      	leal	0x40(%rbx), %ecx
  4cf929:      	cmpl	$0xc0, %ecx
  ...
  4cfb10:      	jmp	0x4cfb66 <wf_lex_tile_core+0x5a6>
  4cfb12:      	vextracti32x4	$0x2, %zmm0, %xmm2
  4cfb19:      	vpmovzxbd	%xmm2, %zmm2    # zmm2 = xmm2[0],zero,zero,zero,xmm2[1],zero,zero,zero,xmm2[2],zero,zero,zero,xmm2[3],zero,zero,zero,xmm2[4],zero,zero,zero,xmm2[5],zero,zero,zero,xmm2[6],zero,zero,zero,xmm2[7],zero,zero,zero,xmm2[8],zero,zero,zero,xmm2[9],zero,zero,zero,xmm2[10],zero,zero,zero,xmm2[11],zero,zero,zero,xmm2[12],zero,zero,zero,xmm2[13],zero,zero,zero,xmm2[14],zero,zero,zero,xmm2[15],zero,zero,zero
  4cfb1f:      	vpaddd	%zmm2, %zmm1, %zmm2
  4cfb25:      	vmovdqu64	%zmm2, 0x80(%r10,%rdi,4)
  4cfb2d:      	cmpl	$0x31, %ecx
  4cfb30:      	jb	0x4cf8e6 <wf_lex_tile_core+0x326>
  4cfb36:      	vextracti32x4	$0x3, %zmm0, %xmm0
  4cfb3d:      	vpmovzxbd	%xmm0, %zmm0    # zmm0 = xmm0[0],zero,zero,zero,xmm0[1],zero,zero,zero,xmm0[2],zero,zero,zero,xmm0[3],zero,zero,zero,xmm0[4],zero,zero,zero,xmm0[5],zero,zero,zero,xmm0[6],zero,zero,zero,xmm0[7],zero,zero,zero,xmm0[8],zero,zero,zero,xmm0[9],zero,zero,zero,xmm0[10],zero,zero,zero,xmm0[11],zero,zero,zero,xmm0[12],zero,zero,zero,xmm0[13],zero,zero,zero,xmm0[14],zero,zero,zero,xmm0[15],zero,zero,zero
  4cfb43:      	vpaddd	%zmm0, %zmm1, %zmm0
  4cfb49:      	vmovdqu64	%zmm0, 0xc0(%r10,%rdi,4)
  4cfb51:      	jmp	0x4cf8e6 <wf_lex_tile_core+0x326>
  4cfb56:      	decl	%eax
  4cfb58:      	xorl	%ebx, %ebx
  4cfb5a:      	movl	(%r10,%rax,4), %ebp
  4cfb5e:      	jmp	0x4cf906 <wf_lex_tile_core+0x346>
  4cfb63:      	movq	%r12, %r15
