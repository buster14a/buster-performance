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

00000000000008c0 <short_frame>:
 8c0:	rex push %rbp
 8c2:	mov    %rsp,%rbp
 8c5:	sub    $0x50,%rsp
 8c9:	mov    0x10(%rbp),%rax
 8cd:	mov    $0x9,%r10d
 8d3:	mov    %rax,(%rsp)
 8d7:	mov    %r10,0x8(%rsp)
 8dc:	call   8e1 <short_frame+0x21>
			8dd: R_X86_64_PLT32	digits-0x4
 8e1:	leave
 8e2:	ret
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

00000000000008f0 <read_local>:
 8f0:	rex push %rbp
 8f2:	mov    %rsp,%rbp
 8f5:	sub    $0x40,%rsp
 8f9:	mov    0x0(%rip),%rax        # 900 <read_local+0x10>
			8fc: R_X86_64_PC32	escaped-0x4
 900:	mov    (%rax),%ecx
 902:	mov    %rcx,%rax
 905:	leave
 906:	ret
 907:	int3
 908:	int3
 909:	int3
 90a:	int3
 90b:	int3
 90c:	int3
 90d:	int3
 90e:	int3
 90f:	int3

0000000000000910 <escape>:
 910:	rex push %rbp
 912:	mov    %rsp,%rbp
 915:	sub    $0x50,%rsp
 919:	lea    -0x8(%rbp),%rax
 91d:	mov    %edi,-0x8(%rbp)
 920:	mov    %rax,0x0(%rip)        # 927 <escape+0x17>
			923: R_X86_64_PC32	escaped-0x4
 927:	call   92c <escape+0x1c>
			928: R_X86_64_PLT32	read_local-0x4
 92c:	leave
 92d:	ret
 92e:	int3
 92f:	int3

0000000000000930 <read_at>:
 930:	rex push %rbp
 932:	mov    %rsp,%rbp
 935:	sub    $0x40,%rsp
 939:	mov    (%rdi),%eax
 93b:	leave
 93c:	ret
 93d:	int3
 93e:	int3
 93f:	int3

0000000000000940 <variable>:
 940:	rex push %rbp
 942:	mov    %rsp,%rbp
 945:	sub    $0x40,%rsp
 949:	movslq %edi,%rax
 94c:	shl    $0x2,%rax
 950:	mov    %rax,%rcx
 953:	add    $0xf,%rcx
 957:	and    $0xfffffffffffffff0,%rcx
 95b:	sub    %rcx,%rsp
 95e:	lea    (%rsp),%rcx
 962:	mov    %edi,%eax
 964:	sub    $0x1,%eax
 967:	movslq %eax,%rdx
 96a:	mov    %edi,(%rcx,%rdx,4)
 96d:	movslq %edi,%rax
 970:	lea    (%rcx,%rax,4),%rdx
 974:	lea    -0x4(%rdx),%rdi
 978:	call   97d <variable+0x3d>
			979: R_X86_64_PLT32	read_at-0x4
 97d:	leave
 97e:	ret
 97f:	int3

0000000000000980 <allocated>:
 980:	rex push %rbp
 982:	mov    %rsp,%rbp
 985:	sub    $0x40,%rsp
 989:	movslq %edi,%rax
 98c:	mov    %rax,%rcx
 98f:	add    $0xf,%rcx
 993:	and    $0xfffffffffffffff0,%rcx
 997:	sub    %rcx,%rsp
 99a:	lea    (%rsp),%rcx
 99e:	mov    %edi,(%rcx)
 9a0:	mov    %rcx,%rdi
 9a3:	call   9a8 <allocated+0x28>
			9a4: R_X86_64_PLT32	read_at-0x4
 9a8:	leave
 9a9:	ret
 9aa:	int3
 9ab:	int3
 9ac:	int3
 9ad:	int3
 9ae:	int3
 9af:	int3

00000000000009b0 <realigned>:
 9b0:	rex push %rbp
 9b2:	mov    %rsp,%rbp
 9b5:	sub    $0x80,%rsp
 9bc:	lea    -0x40(%rbp),%rax
 9c0:	mov    %rax,%rcx
 9c3:	add    $0x30,%rcx
 9c7:	and    $0xffffffffffffffc0,%rcx
 9cb:	mov    %rcx,%rax
 9ce:	mov    %edi,(%rax)
 9d0:	mov    %rax,%rdi
 9d3:	call   9d8 <realigned+0x28>
			9d4: R_X86_64_PLT32	read_at-0x4
 9d8:	leave
 9d9:	ret
 9da:	int3
 9db:	int3
 9dc:	int3
 9dd:	int3
 9de:	int3
 9df:	int3

00000000000009e0 <second>:
 9e0:	rex push %rbp
 9e2:	mov    %rsp,%rbp
 9e5:	rex push %rbx
 9e7:	sub    $0x48,%rsp
 9eb:	mov    %rdi,%rbx
 9ee:	lea    0x0(%rip),%rdi        # 9f5 <second+0x15>
			9f1: R_X86_64_PC32	env-0x4
 9f5:	call   9fa <second+0x1a>
			9f6: R_X86_64_PLT32	_setjmp-0x4
 9fa:	test   %eax,%eax
 9fc:	je     a09 <second+0x29>
 9fe:	mov    $0xffffffff,%eax
 a03:	mov    -0x8(%rbp),%rbx
 a07:	leave
 a08:	ret
 a09:	mov    %rbx,%rdi
 a0c:	call   a11 <second+0x31>
			a0d: R_X86_64_PLT32	odd-0x4
 a11:	mov    -0x8(%rbp),%rbx
 a15:	leave
 a16:	ret
 a17:	int3
 a18:	int3
 a19:	int3
 a1a:	int3
 a1b:	int3
 a1c:	int3
 a1d:	int3
 a1e:	int3
 a1f:	int3

0000000000000a20 <from_var>:
 a20:	rex push %rbp
 a22:	mov    %rsp,%rbp
 a25:	sub    $0x40,%rsp
 a29:	call   a2e <from_var+0xe>
			a2a: R_X86_64_PLT32	odd-0x4
 a2e:	leave
 a2f:	ret

0000000000000a30 <var>:
 a30:	rex push %rbp
 a32:	mov    %rsp,%rbp
 a35:	sub    $0x40,%rsp
 a39:	mov    %rdi,%rax
 a3c:	leave
 a3d:	ret
 a3e:	int3
 a3f:	int3

0000000000000a40 <to_var>:
 a40:	rex push %rbp
 a42:	mov    %rsp,%rbp
 a45:	sub    $0x40,%rsp
 a49:	movsd  0x0(%rip),%xmm0        # a51 <to_var+0x11>
			a4d: R_X86_64_PC32	.rodata+0x1c
 a51:	mov    $0x1,%eax
 a56:	call   a5b <to_var+0x1b>
			a57: R_X86_64_PLT32	var-0x4
 a5b:	leave
 a5c:	ret
 a5d:	int3
 a5e:	int3
 a5f:	int3

0000000000000a60 <convert>:
 a60:	rex push %rbp
 a62:	mov    %rsp,%rbp
 a65:	sub    $0x40,%rsp
 a69:	call   a6e <convert+0xe>
			a6a: R_X86_64_PLT32	odd-0x4
 a6e:	movslq %eax,%rcx
 a71:	mov    %rcx,%rax
 a74:	leave
 a75:	ret
 a76:	int3
 a77:	int3
 a78:	int3
 a79:	int3
 a7a:	int3
 a7b:	int3
 a7c:	int3
 a7d:	int3
 a7e:	int3
 a7f:	int3

0000000000000a80 <work>:
 a80:	rex push %rbp
 a82:	mov    %rsp,%rbp
 a85:	sub    $0x40,%rsp
 a89:	call   a8e <work+0xe>
			a8a: R_X86_64_PLT32	odd-0x4
 a8e:	add    $0x1,%eax
 a91:	leave
 a92:	ret
 a93:	int3
 a94:	int3
 a95:	int3
 a96:	int3
 a97:	int3
 a98:	int3
 a99:	int3
 a9a:	int3
 a9b:	int3
 a9c:	int3
 a9d:	int3
 a9e:	int3
 a9f:	int3

0000000000000aa0 <discard>:
 aa0:	rex push %rbp
 aa2:	mov    %rsp,%rbp
 aa5:	rex push %rbx
 aa7:	sub    $0x48,%rsp
 aab:	mov    %rdi,%rbx
 aae:	mov    %rbx,%rdi
 ab1:	call   ab6 <discard+0x16>
			ab2: R_X86_64_PLT32	odd-0x4
 ab6:	mov    %rbx,%rax
 ab9:	mov    -0x8(%rbp),%rbx
 abd:	leave
 abe:	ret
 abf:	int3

0000000000000ac0 <main>:
