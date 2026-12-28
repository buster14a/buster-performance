00000000000006b0 <odd>:
     6b0:	rex push %rbp
     6b2:	mov    %rsp,%rbp
     6b5:	sub    $0x40,%rsp
     6b9:	test   %edi,%edi
     6bb:	je     6cb <odd+0x1b>
     6bd:	mov    %edi,%eax
     6bf:	sub    $0x1,%eax
     6c2:	mov    %rax,%rdi
     6c5:	leave
     6c6:	jmp    6cb <odd+0x1b>
			6c7: R_X86_64_PLT32	even-0x4
     6cb:	mov    $0x0,%eax
     6d0:	leave
     6d1:	ret
     6d2:	int3
     6d3:	int3
     6d4:	int3
     6d5:	int3
     6d6:	int3
     6d7:	int3
     6d8:	int3
     6d9:	int3
     6da:	int3
     6db:	int3
     6dc:	int3
     6dd:	int3
     6de:	int3
     6df:	int3

00000000000006e0 <even>:
     6e0:	rex push %rbp
     6e2:	mov    %rsp,%rbp
     6e5:	sub    $0x40,%rsp
     6e9:	test   %edi,%edi
     6eb:	je     6fb <even+0x1b>
     6ed:	mov    %edi,%eax
     6ef:	sub    $0x1,%eax
     6f2:	mov    %rax,%rdi
     6f5:	leave
     6f6:	jmp    6fb <even+0x1b>
			6f7: R_X86_64_PLT32	odd-0x4
     6fb:	mov    $0x1,%eax
     700:	leave
     701:	ret
     702:	int3
     703:	int3
     704:	int3
     705:	int3
     706:	int3
     707:	int3
     708:	int3
     709:	int3
     70a:	int3
     70b:	int3
     70c:	int3
     70d:	int3
     70e:	int3
     70f:	int3

0000000000000710 <cycle>:
     710:	rex push %rbp
     712:	mov    %rsp,%rbp
     715:	sub    $0x40,%rsp
     719:	test   %rdi,%rdi
     71c:	je     742 <cycle+0x32>
     71e:	mov    %rdi,%rax
     721:	sub    $0x1,%rax
     725:	mov    0x0(%rip),%r10        # 72c <cycle+0x1c>
			728: R_X86_64_PC32	next-0x4
     72c:	mov    %rax,%rdi
     72f:	xchg   %r9,%rsi
     732:	xchg   %r8,%rsi
     735:	xchg   %rsi,%rdx
     738:	xchg   %rdx,%rcx
     73b:	mov    %r10,%r11
     73e:	leave
     73f:	jmp    *%r11
     742:	imul   $0xa,%rdx,%rax
     746:	mov    %rsi,%rdi
     749:	add    %rax,%rdi
     74c:	imul   $0x64,%rcx,%rax
     750:	add    %rax,%rdi
     753:	imul   $0x3e8,%r8,%rax
     75a:	add    %rax,%rdi
     75d:	imul   $0x2710,%r9,%rax
     764:	add    %rax,%rdi
     767:	mov    %rdi,%rax
     76a:	leave
     76b:	ret
     76c:	int3
     76d:	int3
     76e:	int3
     76f:	int3

0000000000000770 <start>:
     770:	rex push %rbp
     772:	mov    %rsp,%rbp
     775:	sub    $0x40,%rsp
     779:	mov    $0x1,%eax
     77e:	mov    $0x2,%edx
     783:	mov    $0x3,%ecx
     788:	mov    $0x4,%r8d
     78e:	mov    $0x5,%r9d
     794:	mov    %rdi,%r11
     797:	mov    %rsi,%rdi
     79a:	mov    %rax,%rsi
     79d:	leave
     79e:	jmp    *%r11
     7a1:	int3
     7a2:	int3
     7a3:	int3
     7a4:	int3
     7a5:	int3
     7a6:	int3
     7a7:	int3
     7a8:	int3
     7a9:	int3
     7aa:	int3
     7ab:	int3
     7ac:	int3
     7ad:	int3
     7ae:	int3
     7af:	int3

00000000000007b0 <digits>:
     7b0:	rex push %rbp
     7b2:	mov    %rsp,%rbp
     7b5:	sub    $0x40,%rsp
     7b9:	mov    0x10(%rbp),%rax
     7bd:	mov    0x18(%rbp),%r10
     7c1:	imul   $0xa,%rdi,%r11
     7c5:	add    %rsi,%r11
     7c8:	imul   $0xa,%r11,%rsi
     7cc:	add    %rdx,%rsi
     7cf:	imul   $0xa,%rsi,%rdx
     7d3:	add    %rcx,%rdx
     7d6:	imul   $0xa,%rdx,%rcx
     7da:	add    %r8,%rcx
     7dd:	imul   $0xa,%rcx,%rdx
     7e1:	add    %r9,%rdx
     7e4:	imul   $0xa,%rdx,%rcx
     7e8:	add    %rax,%rcx
     7eb:	imul   $0xa,%rcx,%rax
     7ef:	add    %r10,%rax
     7f2:	leave
     7f3:	ret
     7f4:	int3
     7f5:	int3
     7f6:	int3
     7f7:	int3
     7f8:	int3
     7f9:	int3
     7fa:	int3
     7fb:	int3
     7fc:	int3
     7fd:	int3
     7fe:	int3
     7ff:	int3

0000000000000800 <shuffle>:
     800:	rex push %rbp
     802:	mov    %rsp,%rbp
     805:	rex push %rbx
     807:	push   %r13
     809:	push   %r14
     80b:	push   %r15
     80d:	push   %r12
     80f:	sub    $0x78,%rsp
     813:	mov    %rdi,%rbx
     816:	mov    %r9,%r12
     819:	mov    %rsi,%r13
     81c:	mov    %rdx,%r14
     81f:	mov    %rcx,%r15
     822:	mov    0x10(%rbp),%rsi
     826:	mov    0x18(%rbp),%rdx
     82a:	mov    %rsi,-0x40(%rbp)
     82e:	mov    %rdx,-0x50(%rbp)
     832:	mov    %rdx,(%rsp)
     836:	mov    %rsi,0x8(%rsp)
     83b:	mov    %r14,%rcx
     83e:	mov    %r15,%rdx
     841:	mov    %rbx,%rsi
     844:	mov    %r13,%rdi
     847:	mov    %r8,%r9
     84a:	mov    %r12,%r8
     84d:	call   852 <shuffle+0x52>
			84e: R_X86_64_PLT32	digits-0x4
     852:	mov    %rax,%rdi
     855:	mov    %r13,0x10(%rbp)
     859:	mov    %rbx,0x18(%rbp)
     85d:	mov    %r15,%rcx
     860:	mov    %r14,%r8
     863:	mov    %r12,%r9
     866:	mov    -0x40(%rbp),%rsi
     86a:	mov    -0x50(%rbp),%rdx
     86e:	mov    -0x8(%rbp),%rbx
     872:	mov    -0x10(%rbp),%r13
     876:	mov    -0x18(%rbp),%r14
     87a:	mov    -0x20(%rbp),%r15
     87e:	mov    -0x28(%rbp),%r12
     882:	leave
     883:	jmp    888 <shuffle+0x88>
			884: R_X86_64_PLT32	digits-0x4
     888:	int3
     889:	int3
     88a:	int3
     88b:	int3
     88c:	int3
     88d:	int3
     88e:	int3
     88f:	int3

0000000000000890 <swap>:
     890:	rex push %rbp
     892:	mov    %rsp,%rbp
     895:	sub    $0x40,%rsp
     899:	xorps  %xmm0,%xmm1
     89c:	xorps  %xmm1,%xmm0
     89f:	xorps  %xmm0,%xmm1
     8a2:	mov    %rdi,%r11
     8a5:	leave
     8a6:	jmp    *%r11
     8a9:	int3
     8aa:	int3
     8ab:	int3
     8ac:	int3
     8ad:	int3
     8ae:	int3
     8af:	int3

00000000000008b0 <sub>:
     8b0:	rex push %rbp
     8b2:	mov    %rsp,%rbp
     8b5:	sub    $0x40,%rsp
     8b9:	subsd  %xmm1,%xmm0
     8bd:	leave
     8be:	ret
     8bf:	int3

00000000000008c0 <old_direct>:
     8c0:	rex push %rbp
     8c2:	mov    %rsp,%rbp
     8c5:	sub    $0x40,%rsp
     8c9:	cvtss2sd %xmm0,%xmm1
     8cd:	movswl %di,%eax
     8d0:	mov    %rax,%rdi
     8d3:	movaps %xmm1,%xmm0
     8d6:	mov    $0x1,%eax
     8db:	call   8e0 <old_direct+0x20>
			8dc: R_X86_64_PLT32	promoted-0x4
     8e0:	leave
     8e1:	ret
     8e2:	int3
     8e3:	int3
     8e4:	int3
     8e5:	int3
     8e6:	int3
     8e7:	int3
     8e8:	int3
     8e9:	int3
     8ea:	int3
     8eb:	int3
     8ec:	int3
     8ed:	int3
     8ee:	int3
     8ef:	int3

00000000000008f0 <old_indirect>:
     8f0:	rex push %rbp
     8f2:	mov    %rsp,%rbp
     8f5:	sub    $0x40,%rsp
     8f9:	cvtss2sd %xmm0,%xmm1
     8fd:	movswl %si,%eax
     900:	mov    %rdi,%r11
     903:	mov    %rax,%rdi
     906:	movaps %xmm1,%xmm0
     909:	mov    $0x1,%eax
     90e:	call   *%r11
     911:	leave
     912:	ret
     913:	int3
     914:	int3
     915:	int3
     916:	int3
     917:	int3
     918:	int3
     919:	int3
     91a:	int3
     91b:	int3
     91c:	int3
     91d:	int3
     91e:	int3
     91f:	int3

0000000000000920 <old_integer>:
     920:	rex push %rbp
     922:	mov    %rsp,%rbp
     925:	sub    $0x40,%rsp
     929:	movsbl %sil,%eax
     92d:	mov    %rdi,%r11
     930:	mov    %rax,%rdi
     933:	mov    $0x0,%eax
     938:	call   *%r11
     93b:	leave
     93c:	ret
     93d:	int3
     93e:	int3
     93f:	int3

0000000000000940 <promoted>:
     940:	rex push %rbp
     942:	mov    %rsp,%rbp
     945:	sub    $0x40,%rsp
     949:	mov    $0x4,%eax
     94e:	xorps  %xmm1,%xmm1
     951:	cvtsi2sd %eax,%xmm1
     955:	mulsd  %xmm0,%xmm1
     959:	cvttsd2si %xmm1,%rax
     95e:	movslq %edi,%rcx
     961:	add    %rcx,%rax
     964:	leave
     965:	ret
     966:	int3
     967:	int3
     968:	int3
     969:	int3
     96a:	int3
     96b:	int3
     96c:	int3
     96d:	int3
     96e:	int3
     96f:	int3

0000000000000970 <fixed_direct>:
     970:	rex push %rbp
     972:	mov    %rsp,%rbp
     975:	sub    $0x40,%rsp
     979:	cvtss2sd %xmm0,%xmm1
     97d:	movswl %di,%eax
     980:	mov    %rax,%rdi
     983:	movaps %xmm1,%xmm0
     986:	leave
     987:	jmp    98c <fixed_direct+0x1c>
			988: R_X86_64_PLT32	promoted-0x4
     98c:	int3
     98d:	int3
     98e:	int3
     98f:	int3

0000000000000990 <fixed_indirect>:
     990:	rex push %rbp
     992:	mov    %rsp,%rbp
     995:	sub    $0x40,%rsp
     999:	cvtss2sd %xmm0,%xmm1
     99d:	movswl %si,%eax
     9a0:	mov    %rdi,%r11
     9a3:	mov    %rax,%rdi
     9a6:	movaps %xmm1,%xmm0
     9a9:	leave
     9aa:	jmp    *%r11
     9ad:	int3
     9ae:	int3
     9af:	int3

00000000000009b0 <short_frame>:
     9b0:	rex push %rbp
     9b2:	mov    %rsp,%rbp
     9b5:	sub    $0x50,%rsp
     9b9:	mov    0x10(%rbp),%rax
     9bd:	mov    $0x9,%r10d
     9c3:	mov    %rax,(%rsp)
     9c7:	mov    %r10,0x8(%rsp)
     9cc:	call   9d1 <short_frame+0x21>
			9cd: R_X86_64_PLT32	digits-0x4
     9d1:	leave
     9d2:	ret
     9d3:	int3
     9d4:	int3
     9d5:	int3
     9d6:	int3
     9d7:	int3
     9d8:	int3
     9d9:	int3
     9da:	int3
     9db:	int3
     9dc:	int3
     9dd:	int3
     9de:	int3
     9df:	int3

00000000000009e0 <read_local>:
     9e0:	rex push %rbp
     9e2:	mov    %rsp,%rbp
     9e5:	sub    $0x40,%rsp
     9e9:	mov    0x0(%rip),%rax        # 9f0 <read_local+0x10>
			9ec: R_X86_64_PC32	escaped-0x4
     9f0:	mov    (%rax),%ecx
     9f2:	mov    %rcx,%rax
     9f5:	leave
     9f6:	ret
     9f7:	int3
     9f8:	int3
     9f9:	int3
     9fa:	int3
     9fb:	int3
     9fc:	int3
     9fd:	int3
     9fe:	int3
     9ff:	int3

0000000000000a00 <escape>:
     a00:	rex push %rbp
     a02:	mov    %rsp,%rbp
     a05:	sub    $0x50,%rsp
     a09:	lea    -0x8(%rbp),%rax
     a0d:	mov    %edi,-0x8(%rbp)
     a10:	mov    %rax,0x0(%rip)        # a17 <escape+0x17>
			a13: R_X86_64_PC32	escaped-0x4
     a17:	call   a1c <escape+0x1c>
			a18: R_X86_64_PLT32	read_local-0x4
     a1c:	leave
     a1d:	ret
     a1e:	int3
     a1f:	int3

0000000000000a20 <read_at>:
     a20:	rex push %rbp
     a22:	mov    %rsp,%rbp
     a25:	sub    $0x40,%rsp
     a29:	mov    (%rdi),%eax
     a2b:	leave
     a2c:	ret
     a2d:	int3
     a2e:	int3
     a2f:	int3

0000000000000a30 <variable>:
     a30:	rex push %rbp
     a32:	mov    %rsp,%rbp
     a35:	sub    $0x40,%rsp
     a39:	movslq %edi,%rax
     a3c:	shl    $0x2,%rax
     a40:	mov    %rax,%rcx
     a43:	add    $0xf,%rcx
     a47:	and    $0xfffffffffffffff0,%rcx
     a4b:	sub    %rcx,%rsp
     a4e:	lea    (%rsp),%rcx
     a52:	mov    %edi,%eax
     a54:	sub    $0x1,%eax
     a57:	movslq %eax,%rdx
     a5a:	mov    %edi,(%rcx,%rdx,4)
     a5d:	movslq %edi,%rax
     a60:	lea    (%rcx,%rax,4),%rdx
     a64:	lea    -0x4(%rdx),%rdi
     a68:	call   a6d <variable+0x3d>
			a69: R_X86_64_PLT32	read_at-0x4
     a6d:	leave
     a6e:	ret
     a6f:	int3

0000000000000a70 <allocated>:
     a70:	rex push %rbp
     a72:	mov    %rsp,%rbp
     a75:	sub    $0x40,%rsp
     a79:	movslq %edi,%rax
     a7c:	mov    %rax,%rcx
     a7f:	add    $0xf,%rcx
     a83:	and    $0xfffffffffffffff0,%rcx
     a87:	sub    %rcx,%rsp
     a8a:	lea    (%rsp),%rcx
     a8e:	mov    %edi,(%rcx)
     a90:	mov    %rcx,%rdi
     a93:	call   a98 <allocated+0x28>
			a94: R_X86_64_PLT32	read_at-0x4
     a98:	leave
     a99:	ret
     a9a:	int3
     a9b:	int3
     a9c:	int3
     a9d:	int3
     a9e:	int3
     a9f:	int3

0000000000000aa0 <realigned>:
     aa0:	rex push %rbp
     aa2:	mov    %rsp,%rbp
     aa5:	sub    $0x80,%rsp
     aac:	lea    -0x40(%rbp),%rax
     ab0:	mov    %rax,%rcx
     ab3:	add    $0x30,%rcx
     ab7:	and    $0xffffffffffffffc0,%rcx
     abb:	mov    %rcx,%rax
     abe:	mov    %edi,(%rax)
     ac0:	mov    %rax,%rdi
     ac3:	call   ac8 <realigned+0x28>
			ac4: R_X86_64_PLT32	read_at-0x4
     ac8:	leave
     ac9:	ret
     aca:	int3
     acb:	int3
     acc:	int3
     acd:	int3
     ace:	int3
     acf:	int3

0000000000000ad0 <second>:
     ad0:	rex push %rbp
     ad2:	mov    %rsp,%rbp
     ad5:	rex push %rbx
     ad7:	sub    $0x48,%rsp
     adb:	mov    %rdi,%rbx
     ade:	lea    0x0(%rip),%rdi        # ae5 <second+0x15>
			ae1: R_X86_64_PC32	env-0x4
     ae5:	call   aea <second+0x1a>
			ae6: R_X86_64_PLT32	_setjmp-0x4
     aea:	test   %eax,%eax
     aec:	je     af9 <second+0x29>
     aee:	mov    $0xffffffff,%eax
     af3:	mov    -0x8(%rbp),%rbx
     af7:	leave
     af8:	ret
     af9:	mov    %rbx,%rdi
     afc:	call   b01 <second+0x31>
			afd: R_X86_64_PLT32	odd-0x4
     b01:	mov    -0x8(%rbp),%rbx
     b05:	leave
     b06:	ret
     b07:	int3
     b08:	int3
     b09:	int3
     b0a:	int3
     b0b:	int3
     b0c:	int3
     b0d:	int3
     b0e:	int3
     b0f:	int3

0000000000000b10 <from_var>:
     b10:	rex push %rbp
     b12:	mov    %rsp,%rbp
     b15:	sub    $0x40,%rsp
     b19:	call   b1e <from_var+0xe>
			b1a: R_X86_64_PLT32	odd-0x4
     b1e:	leave
     b1f:	ret

0000000000000b20 <var>:
     b20:	rex push %rbp
     b22:	mov    %rsp,%rbp
     b25:	sub    $0x40,%rsp
     b29:	mov    %rdi,%rax
     b2c:	leave
     b2d:	ret
     b2e:	int3
     b2f:	int3

0000000000000b30 <to_var>:
     b30:	rex push %rbp
     b32:	mov    %rsp,%rbp
     b35:	sub    $0x40,%rsp
     b39:	movsd  0x0(%rip),%xmm0        # b41 <to_var+0x11>
			b3d: R_X86_64_PC32	.rodata+0x1c
     b41:	mov    $0x1,%eax
     b46:	call   b4b <to_var+0x1b>
			b47: R_X86_64_PLT32	var-0x4
     b4b:	leave
     b4c:	ret
     b4d:	int3
     b4e:	int3
     b4f:	int3

0000000000000b50 <convert>:
     b50:	rex push %rbp
     b52:	mov    %rsp,%rbp
     b55:	sub    $0x40,%rsp
     b59:	call   b5e <convert+0xe>
			b5a: R_X86_64_PLT32	odd-0x4
     b5e:	movslq %eax,%rcx
     b61:	mov    %rcx,%rax
     b64:	leave
     b65:	ret
     b66:	int3
     b67:	int3
     b68:	int3
     b69:	int3
     b6a:	int3
     b6b:	int3
     b6c:	int3
     b6d:	int3
     b6e:	int3
     b6f:	int3

0000000000000b70 <work>:
     b70:	rex push %rbp
     b72:	mov    %rsp,%rbp
     b75:	sub    $0x40,%rsp
     b79:	call   b7e <work+0xe>
			b7a: R_X86_64_PLT32	odd-0x4
     b7e:	add    $0x1,%eax
     b81:	leave
     b82:	ret
     b83:	int3
     b84:	int3
     b85:	int3
     b86:	int3
     b87:	int3
     b88:	int3
     b89:	int3
     b8a:	int3
     b8b:	int3
     b8c:	int3
     b8d:	int3
     b8e:	int3
     b8f:	int3

0000000000000b90 <discard>:
     b90:	rex push %rbp
     b92:	mov    %rsp,%rbp
     b95:	rex push %rbx
     b97:	sub    $0x48,%rsp
     b9b:	mov    %rdi,%rbx
     b9e:	mov    %rbx,%rdi
     ba1:	call   ba6 <discard+0x16>
			ba2: R_X86_64_PLT32	odd-0x4
     ba6:	mov    %rbx,%rax
     ba9:	mov    -0x8(%rbp),%rbx
     bad:	leave
     bae:	ret
     baf:	int3

0000000000000bb0 <main>:
