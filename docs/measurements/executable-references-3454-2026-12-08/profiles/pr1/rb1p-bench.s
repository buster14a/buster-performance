
rf/compiler-rb1p:     file format elf64-x86-64


Disassembly of section .text.buster_start:

Disassembly of section .text.buster_checker:

Disassembly of section .text:

0000000004e8e720 <executable_benchmark_references>:
 4e8e720:	push   %rbp
 4e8e721:	mov    %rsp,%rbp
 4e8e724:	push   %r15
 4e8e726:	push   %r14
 4e8e728:	push   %r13
 4e8e72a:	push   %r12
 4e8e72c:	push   %rbx
 4e8e72d:	and    $0xffffffffffffffc0,%rsp
 4e8e731:	sub    $0x440,%rsp
 4e8e738:	mov    %edx,0x6c(%rsp)
 4e8e73c:	mov    %esi,0x70(%rsp)
 4e8e740:	mov    %edi,0x68(%rsp)
 4e8e744:	lea    0x200(%rsp),%rdi
 4e8e74c:	mov    $0x29914,%esi
 4e8e751:	mov    $0x10000,%edx
 4e8e756:	call   4ea08d0 <arena_reserve_small>
 4e8e75b:	lea    0x298(%rsp),%rdi
 4e8e763:	mov    $0x1000,%esi
 4e8e768:	mov    $0x10000,%edx
 4e8e76d:	call   4ea08d0 <arena_reserve_small>
 4e8e772:	mov    %fs:0x0,%rax
 4e8e77b:	cmpq   $0x0,%fs:0xffffffffffffc738
 4e8e785:	lea    -0x38c8(%rax),%rbx
 4e8e78c:	jne    4e8e7cd <executable_benchmark_references+0xad>
 4e8e78e:	lea    0x78(%rsp),%rdi
 4e8e793:	movabs $0x1000000000,%rsi
 4e8e79d:	mov    $0x400000,%edx
 4e8e7a2:	call   4ea08d0 <arena_reserve_small>
 4e8e7a7:	vmovdqu64 0xa0(%rsp),%zmm1
 4e8e7b2:	vmovdqu64 0x78(%rsp),%zmm0
 4e8e7bd:	vmovdqu64 %zmm1,0x28(%rbx)
 4e8e7c7:	vmovdqu64 %zmm0,(%rbx)
 4e8e7cd:	mov    %fs:0xffffffffffffc740,%rax
 4e8e7d6:	mov    $0x1eb0,%esi
 4e8e7db:	mov    $0x8,%edx
 4e8e7e0:	mov    %rbx,%rdi
 4e8e7e3:	mov    %rax,0x28(%rsp)
 4e8e7e8:	vzeroupper
 4e8e7eb:	call   4e9ff90 <arena_push>
 4e8e7f0:	mov    $0x1f48,%esi
 4e8e7f5:	mov    $0x8,%edx
 4e8e7fa:	mov    %rbx,%rdi
 4e8e7fd:	mov    %rax,%r14
 4e8e800:	call   4e9ff90 <arena_push>
 4e8e805:	mov    $0x210,%esi
 4e8e80a:	mov    $0x8,%edx
 4e8e80f:	mov    %rbx,%rdi
 4e8e812:	mov    %rax,%r13
 4e8e815:	call   4e9ff90 <arena_push>
 4e8e81a:	mov    $0x210,%esi
 4e8e81f:	mov    $0x8,%edx
 4e8e824:	mov    %rbx,%rdi
 4e8e827:	mov    %rax,%r15
 4e8e82a:	call   4e9ff90 <arena_push>
 4e8e82f:	mov    $0x210,%esi
 4e8e834:	mov    $0x8,%edx
 4e8e839:	mov    %rbx,%rdi
 4e8e83c:	mov    %rax,0x48(%rsp)
 4e8e841:	call   4e9ff90 <arena_push>
 4e8e846:	mov    $0x8008,%esi
 4e8e84b:	mov    $0x1,%edx
 4e8e850:	mov    %rbx,%rdi
 4e8e853:	mov    %rax,%r12
 4e8e856:	call   4e9ff90 <arena_push>
 4e8e85b:	cmpq   $0x0,0x200(%rsp)
 4e8e864:	mov    %r15,0x38(%rsp)
 4e8e869:	setne  %cl
 4e8e86c:	cmpq   $0x0,0x298(%rsp)
 4e8e875:	setne  %dl
 4e8e878:	and    %cl,%dl
 4e8e87a:	test   %r14,%r14
 4e8e87d:	setne  %cl
 4e8e880:	and    %dl,%cl
 4e8e882:	test   %r13,%r13
 4e8e885:	setne  %dl
 4e8e888:	test   %r15,%r15
 4e8e88b:	mov    %r12,%r15
 4e8e88e:	mov    0x48(%rsp),%r12
 4e8e893:	setne  %sil
 4e8e897:	and    %dl,%sil
 4e8e89a:	and    %cl,%sil
 4e8e89d:	test   %r12,%r12
 4e8e8a0:	setne  %cl
 4e8e8a3:	test   %r15,%r15
 4e8e8a6:	setne  %dl
 4e8e8a9:	and    %cl,%dl
 4e8e8ab:	test   %rax,%rax
 4e8e8ae:	setne  %cl
 4e8e8b1:	and    %dl,%cl
 4e8e8b3:	and    %sil,%cl
 4e8e8b6:	cmp    $0x1,%cl
 4e8e8b9:	jne    4e8fa6b <executable_benchmark_references+0x134b>
 4e8e8bf:	mov    %r13,0x50(%rsp)
 4e8e8c4:	mov    %r14,0x40(%rsp)
 4e8e8c9:	mov    %rax,0x58(%rsp)
 4e8e8ce:	lea    0x78(%rsp),%rdi
 4e8e8d3:	lea    0x200(%rsp),%rsi
 4e8e8db:	lea    0x298(%rsp),%rdx
 4e8e8e3:	vmovdqu -0x431638b(%rip),%xmm0        # b78560 <executable_pointer_bytes.bytes+0x40>
 4e8e8eb:	vmovdqu %xmm0,(%rsp)
 4e8e8f0:	movq   $0x4,0x10(%rsp)
 4e8e8f9:	call   4e9f560 <link_initialize>
 4e8e8fe:	test   %al,%al
 4e8e900:	je     4e8fa6b <executable_benchmark_references+0x134b>
 4e8e906:	mov    0x40(%rsp),%rdi
 4e8e90b:	mov    $0x1eb0,%edx
 4e8e910:	xor    %esi,%esi
 4e8e912:	call   5702760 <memset>
 4e8e917:	mov    0x50(%rsp),%rdi
 4e8e91c:	mov    $0x1f48,%edx
 4e8e921:	xor    %esi,%esi
 4e8e923:	call   5702760 <memset>
 4e8e928:	mov    0x38(%rsp),%rax
 4e8e92d:	vpxor  %xmm0,%xmm0,%xmm0
 4e8e931:	mov    0x28(%rsp),%r13
 4e8e936:	vmovdqu64 %zmm0,0x1c0(%rax)
 4e8e93d:	vmovdqu64 %zmm0,(%rax)
 4e8e943:	vmovdqu64 %zmm0,0x40(%rax)
 4e8e94a:	vmovdqu64 %zmm0,0x80(%rax)
 4e8e951:	vmovdqu64 %zmm0,0xc0(%rax)
 4e8e958:	vmovdqu64 %zmm0,0x100(%rax)
 4e8e95f:	vmovdqu64 %zmm0,0x140(%rax)
 4e8e966:	vmovdqu64 %zmm0,0x180(%rax)
 4e8e96d:	vmovdqu64 %zmm0,0x1d0(%rax)
 4e8e977:	vmovdqu64 %zmm0,0x1c0(%r12)
 4e8e97f:	vmovdqu64 %zmm0,(%r12)
 4e8e986:	vmovdqu64 %zmm0,0x40(%r12)
 4e8e98e:	vmovdqu64 %zmm0,0x80(%r12)
 4e8e996:	vmovdqu64 %zmm0,0xc0(%r12)
 4e8e99e:	vmovdqu64 %zmm0,0x100(%r12)
 4e8e9a6:	vmovdqu64 %zmm0,0x140(%r12)
 4e8e9ae:	vmovdqu64 %zmm0,0x180(%r12)
 4e8e9b6:	vmovdqu64 %zmm0,0x1d0(%r12)
 4e8e9c1:	vmovdqu64 %zmm0,0x1c0(%r15)
 4e8e9c8:	vmovdqu64 %zmm0,(%r15)
 4e8e9ce:	vmovdqu64 %zmm0,0x40(%r15)
 4e8e9d5:	vmovdqu64 %zmm0,0x80(%r15)
 4e8e9dc:	vmovdqu64 %zmm0,0xc0(%r15)
 4e8e9e3:	vmovdqu64 %zmm0,0x100(%r15)
 4e8e9ea:	vmovdqu64 %zmm0,0x140(%r15)
 4e8e9f1:	vmovdqu64 %zmm0,0x180(%r15)
 4e8e9f8:	vmovdqu64 %zmm0,0x1d0(%r15)
 4e8ea02:	mov    0xe0(%rsp),%ebx
 4e8ea09:	cmp    0xe4(%rsp),%ebx
 4e8ea10:	jne    4e8ea61 <executable_benchmark_references+0x341>
 4e8ea12:	cmpl   $0x0,0x1b0(%rsp)
 4e8ea1a:	jne    4e8ea27 <executable_benchmark_references+0x307>
 4e8ea1c:	movl   $0x1,0x1b0(%rsp)
 4e8ea27:	movq   $0x0,0x20(%rsp)
 4e8ea30:	cmp    %fs:0xffffffffffffc740,%r13
 4e8ea39:	jbe    4e8fa88 <executable_benchmark_references+0x1368>
 4e8ea3f:	lea    -0x430d219(%rip),%rdi        # b8182d <executable_class_flags+0x518d>
 4e8ea46:	lea    -0x430d208(%rip),%rsi        # b81845 <executable_class_flags+0x51a5>
 4e8ea4d:	lea    -0x430d1f4(%rip),%rcx        # b81860 <executable_class_flags+0x51c0>
 4e8ea54:	mov    $0x909,%edx
 4e8ea59:	vzeroupper
 4e8ea5c:	call   5667f70 <__assert_fail>
 4e8ea61:	mov    0x98(%rsp),%rax
 4e8ea69:	mov    %rbx,%rcx
 4e8ea6c:	shl    $0x4,%rcx
 4e8ea70:	vpxor  %xmm0,%xmm0,%xmm0
 4e8ea74:	movq   $0x0,0x20(%rsp)
 4e8ea7d:	movb   $0xd,(%rax,%rbx,1)
 4e8ea81:	mov    0xa0(%rsp),%rax
 4e8ea89:	movb   $0x3,(%rax,%rbx,1)
 4e8ea8d:	mov    0xa8(%rsp),%rax
 4e8ea95:	movl   $0x0,(%rax,%rbx,4)
 4e8ea9c:	mov    0xb0(%rsp),%rax
 4e8eaa4:	movq   $0x1000,(%rax,%rbx,8)
 4e8eaac:	mov    0xb8(%rsp),%rax
 4e8eab4:	vmovdqu %xmm0,(%rax,%rcx,1)
 4e8eab9:	mov    0xc0(%rsp),%rax
 4e8eac1:	movq   $0x0,(%rax,%rbx,8)
 4e8eac9:	mov    0xc8(%rsp),%rax
 4e8ead1:	movl   $0x0,(%rax,%rbx,4)
 4e8ead8:	mov    0xd0(%rsp),%rax
 4e8eae0:	movl   $0x0,(%rax,%rbx,4)
 4e8eae7:	mov    0xd8(%rsp),%rax
 4e8eaef:	movq   $0x0,(%rax,%rbx,8)
 4e8eaf7:	incl   0xe0(%rsp)
 4e8eafe:	test   %ebx,%ebx
 4e8eb00:	je     4e8fa79 <executable_benchmark_references+0x1359>
 4e8eb06:	mov    0xd8(%rsp),%rax
 4e8eb0e:	mov    $0x11000,%ecx
 4e8eb13:	movq   $0x10000,(%rax,%rbx,8)
 4e8eb1b:	mov    $0x1,%eax
 4e8eb20:	mov    0xe0(%rsp),%edx
 4e8eb27:	cmp    0xe4(%rsp),%edx
 4e8eb2e:	je     4e8ea12 <executable_benchmark_references+0x2f2>
 4e8eb34:	data16 data16 cs nopw 0x0(%rax,%rax,1)
 4e8eb40:	mov    0x98(%rsp),%rdi
 4e8eb48:	xor    %esi,%esi
 4e8eb4a:	cmp    $0x3c,%rax
 4e8eb4e:	setb   %sil
 4e8eb52:	lea    0x8(%rsi,%rsi,4),%esi
 4e8eb56:	mov    %sil,(%rdi,%rdx,1)
 4e8eb5a:	mov    %rdx,%rdi
 4e8eb5d:	shl    $0x4,%rdi
 4e8eb61:	mov    0xa0(%rsp),%rsi
 4e8eb69:	movb   $0x3,(%rsi,%rdx,1)
 4e8eb6d:	mov    0xa8(%rsp),%rsi
 4e8eb75:	movl   $0x0,(%rsi,%rdx,4)
 4e8eb7c:	mov    0xb0(%rsp),%rsi
 4e8eb84:	movq   $0x1000,(%rsi,%rdx,8)
 4e8eb8c:	mov    0xb8(%rsp),%rsi
 4e8eb94:	vmovdqu %xmm0,(%rsi,%rdi,1)
 4e8eb99:	mov    0xc0(%rsp),%rsi
 4e8eba1:	movq   $0x0,(%rsi,%rdx,8)
 4e8eba9:	mov    0xc8(%rsp),%rsi
 4e8ebb1:	movl   $0x0,(%rsi,%rdx,4)
 4e8ebb8:	mov    0xd0(%rsp),%rsi
 4e8ebc0:	movl   $0x0,(%rsi,%rdx,4)
 4e8ebc7:	mov    0xd8(%rsp),%rsi
 4e8ebcf:	movq   $0x0,(%rsi,%rdx,8)
 4e8ebd7:	incl   0xe0(%rsp)
 4e8ebde:	test   %rdx,%rdx
 4e8ebe1:	je     4e8ea27 <executable_benchmark_references+0x307>
 4e8ebe7:	mov    0x20(%rsp),%rsi
 4e8ebec:	mov    0xd8(%rsp),%rdi
 4e8ebf4:	cmp    $0x3c,%rax
 4e8ebf8:	cmove  %edx,%esi
 4e8ebfb:	mov    %rcx,(%rdi,%rdx,8)
 4e8ebff:	mov    %rsi,0x20(%rsp)
 4e8ec04:	cmp    $0x3e,%rax
 4e8ec08:	ja     4e8ed11 <executable_benchmark_references+0x5f1>
 4e8ec0e:	mov    0xe0(%rsp),%edx
 4e8ec15:	cmp    0xe4(%rsp),%edx
 4e8ec1c:	je     4e8ea12 <executable_benchmark_references+0x2f2>
 4e8ec22:	mov    0x98(%rsp),%rdi
 4e8ec2a:	xor    %esi,%esi
 4e8ec2c:	cmp    $0x3b,%rax
 4e8ec30:	setb   %sil
 4e8ec34:	lea    0x8(%rsi,%rsi,4),%esi
 4e8ec38:	mov    %sil,(%rdi,%rdx,1)
 4e8ec3c:	mov    %rdx,%rdi
 4e8ec3f:	shl    $0x4,%rdi
 4e8ec43:	mov    0xa0(%rsp),%rsi
 4e8ec4b:	movb   $0x3,(%rsi,%rdx,1)
 4e8ec4f:	mov    0xa8(%rsp),%rsi
 4e8ec57:	movl   $0x0,(%rsi,%rdx,4)
 4e8ec5e:	mov    0xb0(%rsp),%rsi
 4e8ec66:	movq   $0x1000,(%rsi,%rdx,8)
 4e8ec6e:	mov    0xb8(%rsp),%rsi
 4e8ec76:	vmovdqu %xmm0,(%rsi,%rdi,1)
 4e8ec7b:	mov    0xc0(%rsp),%rsi
 4e8ec83:	movq   $0x0,(%rsi,%rdx,8)
 4e8ec8b:	mov    0xc8(%rsp),%rsi
 4e8ec93:	movl   $0x0,(%rsi,%rdx,4)
 4e8ec9a:	mov    0xd0(%rsp),%rsi
 4e8eca2:	movl   $0x0,(%rsi,%rdx,4)
 4e8eca9:	mov    0xd8(%rsp),%rsi
 4e8ecb1:	movq   $0x0,(%rsi,%rdx,8)
 4e8ecb9:	incl   0xe0(%rsp)
 4e8ecc0:	test   %rdx,%rdx
 4e8ecc3:	je     4e8ea27 <executable_benchmark_references+0x307>
 4e8ecc9:	mov    0x20(%rsp),%rsi
 4e8ecce:	mov    0xd8(%rsp),%rdi
 4e8ecd6:	cmp    $0x3b,%rax
 4e8ecda:	lea    0x1000(%rcx),%r8
 4e8ece1:	cmove  %edx,%esi
 4e8ece4:	mov    %r8,(%rdi,%rdx,8)
 4e8ece8:	add    $0x2000,%rcx
 4e8ecef:	add    $0x2,%rax
 4e8ecf3:	mov    %rsi,0x20(%rsp)
 4e8ecf8:	mov    0xe0(%rsp),%edx
 4e8ecff:	cmp    0xe4(%rsp),%edx
 4e8ed06:	jne    4e8eb40 <executable_benchmark_references+0x420>
 4e8ed0c:	jmp    4e8ea12 <executable_benchmark_references+0x2f2>
 4e8ed11:	mov    0x90(%rsp),%eax
 4e8ed18:	cmp    0x94(%rsp),%eax
 4e8ed1f:	je     4e8ea12 <executable_benchmark_references+0x2f2>
 4e8ed25:	mov    0x1a8(%rsp),%rdi
 4e8ed2d:	mov    $0x5,%esi
 4e8ed32:	mov    $0x1,%edx
 4e8ed37:	vzeroupper
 4e8ed3a:	call   4e9ff90 <arena_push>
 4e8ed3f:	test   %rax,%rax
 4e8ed42:	je     4e8ea12 <executable_benchmark_references+0x2f2>
 4e8ed48:	movl   $0x646e655f,(%rax)
 4e8ed4e:	movb   $0x0,0x4(%rax)
 4e8ed52:	mov    0x90(%rsp),%esi
 4e8ed59:	mov    0x78(%rsp),%rcx
 4e8ed5e:	mov    %rax,(%rcx,%rsi,8)
 4e8ed62:	movabs $0xfca4470a66bc37c3,%rcx
 4e8ed6c:	mov    0x80(%rsp),%rax
 4e8ed74:	movl   $0x4,(%rax,%rsi,4)
 4e8ed7b:	mov    0x88(%rsp),%rax
 4e8ed83:	mov    %rcx,(%rax,%rsi,8)
 4e8ed87:	incl   0x90(%rsp)
 4e8ed8e:	test   %rsi,%rsi
 4e8ed91:	je     4e8ea27 <executable_benchmark_references+0x307>
 4e8ed97:	mov    0x68(%rsp),%r11d
 4e8ed9c:	mov    $0x400000,%edi
 4e8eda1:	mov    $0x88888889,%r9d
 4e8eda7:	xor    %r8d,%r8d
 4e8edaa:	xor    %r13d,%r13d
 4e8edad:	mov    %r13d,%ecx
 4e8edb0:	shr    $0x4,%ecx
 4e8edb3:	xor    %edx,%edx
 4e8edb5:	mov    %r13d,%r14d
 4e8edb8:	mov    %ecx,%eax
 4e8edba:	divl   0x6c(%rsp)
 4e8edbe:	sub    %ecx,%r14d
 4e8edc1:	and    $0xf,%r14d
 4e8edc5:	mov    %r14d,%r10d
 4e8edc8:	test   %edx,%edx
 4e8edca:	mov    0x70(%rsp),%edx
 4e8edce:	sete   %al
 4e8edd1:	inc    %r14d
 4e8edd4:	imul   %edx,%r10d
 4e8edd8:	imul   %edx,%r14d
 4e8eddc:	shr    $0x4,%r10d
 4e8ede0:	shr    $0x4,%r14d
 4e8ede4:	cmp    %r10d,%r14d
 4e8ede7:	mov    %r11d,%r14d
 4e8edea:	setne  %dl
 4e8eded:	cmp    $0x5,%r11d
 4e8edf1:	jne    4e8ee06 <executable_benchmark_references+0x6e6>
 4e8edf3:	add    %ecx,%r10d
 4e8edf6:	lea    -0x4312bdd(%rip),%rcx        # b7c220 <executable_benchmark_references.runtime_mix>
 4e8edfd:	and    $0xf,%r10d
 4e8ee01:	movzbl (%r10,%rcx,1),%r14d
 4e8ee06:	mov    %r13d,%ecx
 4e8ee09:	imul   %r9,%rcx
 4e8ee0d:	shr    $0x25,%rcx
 4e8ee11:	imul   $0x3c,%ecx,%r10d
 4e8ee15:	mov    %ebx,%ecx
 4e8ee17:	sub    %r10d,%ecx
 4e8ee1a:	and    %dl,%al
 4e8ee1c:	je     4e8eeff <executable_benchmark_references+0x7df>
 4e8ee22:	cmp    $0x3,%r14b
 4e8ee26:	ja     4e8f281 <executable_benchmark_references+0xb61>
 4e8ee2c:	movzbl %r14b,%eax
 4e8ee30:	lea    -0x4312b9f(%rip),%rdx        # b7c298 <executable_class_most_log2+0x38>
 4e8ee37:	movslq (%rdx,%rax,4),%rax
 4e8ee3b:	add    %rdx,%rax
 4e8ee3e:	jmp    *%rax
 4e8ee40:	mov    0x138(%rsp),%eax
 4e8ee47:	cmp    0x13c(%rsp),%eax
 4e8ee4e:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8ee54:	cmpl   $0x0,0x90(%rsp)
 4e8ee5c:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8ee62:	mov    %r13d,%ecx
 4e8ee65:	and    $0x3,%ecx
 4e8ee68:	add    0x20(%rsp),%ecx
 4e8ee6c:	cmp    0xe0(%rsp),%ecx
 4e8ee73:	jae    4e8f319 <executable_benchmark_references+0xbf9>
 4e8ee79:	mov    %r8d,%edx
 4e8ee7c:	and    $0xff8,%edx
 4e8ee82:	test   %ecx,%ecx
 4e8ee84:	je     4e8eeb6 <executable_benchmark_references+0x796>
 4e8ee86:	mov    0xb0(%rsp),%r14
 4e8ee8e:	mov    %ecx,%r10d
 4e8ee91:	cmp    %rdx,(%r14,%r10,8)
 4e8ee95:	jb     4e8fa56 <executable_benchmark_references+0x1336>
 4e8ee9b:	mov    0x98(%rsp),%r14
 4e8eea3:	movzbl (%r14,%r10,1),%r10d
 4e8eea8:	add    $0xf7,%r10b
 4e8eeac:	cmp    $0xfd,%r10b
 4e8eeb0:	jbe    4e8fa56 <executable_benchmark_references+0x1336>
 4e8eeb6:	mov    0xe8(%rsp),%r10
 4e8eebe:	movl   $0x0,(%r10,%rax,4)
 4e8eec6:	mov    0xf0(%rsp),%r10
 4e8eece:	mov    %ecx,(%r10,%rax,4)
 4e8eed2:	mov    0xf8(%rsp),%rcx
 4e8eeda:	mov    %rdx,(%rcx,%rax,8)
 4e8eede:	mov    0x100(%rsp),%rcx
 4e8eee6:	movq   $0x0,(%rcx,%rax,8)
 4e8eeee:	mov    0x108(%rsp),%rcx
 4e8eef6:	movb   $0x16,(%rcx,%rax,1)
 4e8eefa:	jmp    4e8efaf <executable_benchmark_references+0x88f>
 4e8eeff:	mov    0x138(%rsp),%eax
 4e8ef06:	cmp    0x13c(%rsp),%eax
 4e8ef0d:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8ef13:	cmpl   $0x0,0x90(%rsp)
 4e8ef1b:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8ef21:	cmp    0xe0(%rsp),%ecx
 4e8ef28:	jae    4e8f319 <executable_benchmark_references+0xbf9>
 4e8ef2e:	mov    %r8d,%edx
 4e8ef31:	and    $0xff8,%edx
 4e8ef37:	test   %ecx,%ecx
 4e8ef39:	je     4e8ef6b <executable_benchmark_references+0x84b>
 4e8ef3b:	mov    0xb0(%rsp),%r14
 4e8ef43:	mov    %ecx,%r10d
 4e8ef46:	cmp    %rdx,(%r14,%r10,8)
 4e8ef4a:	jb     4e8fa56 <executable_benchmark_references+0x1336>
 4e8ef50:	mov    0x98(%rsp),%r14
 4e8ef58:	movzbl (%r14,%r10,1),%r10d
 4e8ef5d:	add    $0xf9,%r10b
 4e8ef61:	cmp    $0x1,%r10b
 4e8ef65:	jbe    4e8fa56 <executable_benchmark_references+0x1336>
 4e8ef6b:	mov    0xe8(%rsp),%r10
 4e8ef73:	movl   $0x0,(%r10,%rax,4)
 4e8ef7b:	mov    0xf0(%rsp),%r10
 4e8ef83:	mov    %ecx,(%r10,%rax,4)
 4e8ef87:	mov    0xf8(%rsp),%rcx
 4e8ef8f:	mov    %rdx,(%rcx,%rax,8)
 4e8ef93:	mov    0x100(%rsp),%rcx
 4e8ef9b:	movq   $0x0,(%rcx,%rax,8)
 4e8efa3:	mov    0x108(%rsp),%rcx
 4e8efab:	movb   $0x11,(%rcx,%rax,1)
 4e8efaf:	mov    0x110(%rsp),%rcx
 4e8efb7:	movb   $0x1,(%rcx,%rax,1)
 4e8efbb:	mov    0x118(%rsp),%rcx
 4e8efc3:	movl   $0x0,(%rcx,%rax,4)
 4e8efca:	mov    0x120(%rsp),%rcx
 4e8efd2:	movl   $0x0,(%rcx,%rax,4)
 4e8efd9:	mov    0x128(%rsp),%rcx
 4e8efe1:	movw   $0x0,(%rcx,%rax,2)
 4e8efe7:	mov    0x130(%rsp),%rcx
 4e8efef:	movl   $0x0,(%rcx,%rax,4)
 4e8eff6:	incl   0x138(%rsp)
 4e8effd:	test   %eax,%eax
 4e8efff:	mov    %r13d,%edx
 4e8f002:	setne  %cl
 4e8f005:	and    $0x7,%edx
 4e8f008:	cmp    $0x3,%edx
 4e8f00b:	sete   %dl
 4e8f00e:	and    %cl,%dl
 4e8f010:	cmp    $0x1,%dl
 4e8f013:	jne    4e8f024 <executable_benchmark_references+0x904>
 4e8f015:	mov    0x118(%rsp),%rcx
 4e8f01d:	mov    %eax,%edx
 4e8f01f:	mov    %eax,(%rcx,%rdx,4)
 4e8f022:	mov    $0x1,%cl
 4e8f024:	test   %cl,%cl
 4e8f026:	je     4e8f337 <executable_benchmark_references+0xc17>
 4e8f02c:	inc    %ebx
 4e8f02e:	add    $0x8,%r8
 4e8f032:	add    $0x10,%rdi
 4e8f036:	cmp    $0xfff,%r13
 4e8f03d:	lea    0x1(%r13),%r13
 4e8f041:	jb     4e8edad <executable_benchmark_references+0x68d>
 4e8f047:	jmp    4e8f337 <executable_benchmark_references+0xc17>
 4e8f04c:	mov    0x138(%rsp),%eax
 4e8f053:	cmp    0x13c(%rsp),%eax
 4e8f05a:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8f060:	cmpl   $0x0,0x90(%rsp)
 4e8f068:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f06e:	cmpl   $0x0,0xe0(%rsp)
 4e8f076:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f07c:	mov    0xe8(%rsp),%rcx
 4e8f084:	movl   $0x0,(%rcx,%rax,4)
 4e8f08b:	mov    0xf0(%rsp),%rcx
 4e8f093:	movl   $0x0,(%rcx,%rax,4)
 4e8f09a:	mov    0xf8(%rsp),%rcx
 4e8f0a2:	mov    %rdi,(%rcx,%rax,8)
 4e8f0a6:	mov    0x100(%rsp),%rcx
 4e8f0ae:	movq   $0x0,(%rcx,%rax,8)
 4e8f0b6:	mov    0x108(%rsp),%rcx
 4e8f0be:	movb   $0x10,(%rcx,%rax,1)
 4e8f0c2:	mov    0x110(%rsp),%rcx
 4e8f0ca:	movb   $0x7,(%rcx,%rax,1)
 4e8f0ce:	jmp    4e8efbb <executable_benchmark_references+0x89b>
 4e8f0d3:	mov    0x138(%rsp),%eax
 4e8f0da:	cmp    0x13c(%rsp),%eax
 4e8f0e1:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8f0e7:	cmpl   $0x0,0x90(%rsp)
 4e8f0ef:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f0f5:	cmp    0xe0(%rsp),%ecx
 4e8f0fc:	jae    4e8f319 <executable_benchmark_references+0xbf9>
 4e8f102:	mov    %r8d,%edx
 4e8f105:	and    $0xff8,%edx
 4e8f10b:	test   %ecx,%ecx
 4e8f10d:	je     4e8f13f <executable_benchmark_references+0xa1f>
 4e8f10f:	mov    0xb0(%rsp),%r14
 4e8f117:	mov    %ecx,%r10d
 4e8f11a:	cmp    %rdx,(%r14,%r10,8)
 4e8f11e:	jb     4e8fa56 <executable_benchmark_references+0x1336>
 4e8f124:	mov    0x98(%rsp),%r14
 4e8f12c:	movzbl (%r14,%r10,1),%r10d
 4e8f131:	add    $0xf9,%r10b
 4e8f135:	cmp    $0x1,%r10b
 4e8f139:	jbe    4e8fa56 <executable_benchmark_references+0x1336>
 4e8f13f:	mov    0xe8(%rsp),%r10
 4e8f147:	movl   $0x0,(%r10,%rax,4)
 4e8f14f:	mov    0xf0(%rsp),%r10
 4e8f157:	mov    %ecx,(%r10,%rax,4)
 4e8f15b:	mov    0xf8(%rsp),%rcx
 4e8f163:	mov    %rdx,(%rcx,%rax,8)
 4e8f167:	mov    0x100(%rsp),%rcx
 4e8f16f:	movq   $0x0,(%rcx,%rax,8)
 4e8f177:	mov    0x108(%rsp),%rcx
 4e8f17f:	movb   $0x1a,(%rcx,%rax,1)
 4e8f183:	mov    0x110(%rsp),%rcx
 4e8f18b:	movb   $0x1,(%rcx,%rax,1)
 4e8f18f:	mov    0x118(%rsp),%rcx
 4e8f197:	movl   $0x0,(%rcx,%rax,4)
 4e8f19e:	mov    0x120(%rsp),%rcx
 4e8f1a6:	movl   $0x0,(%rcx,%rax,4)
 4e8f1ad:	mov    0x128(%rsp),%rcx
 4e8f1b5:	movw   $0x0,(%rcx,%rax,2)
 4e8f1bb:	mov    0x130(%rsp),%rcx
 4e8f1c3:	movl   $0x0,(%rcx,%rax,4)
 4e8f1ca:	incl   0x138(%rsp)
 4e8f1d1:	test   %eax,%eax
 4e8f1d3:	je     4e8fa6b <executable_benchmark_references+0x134b>
 4e8f1d9:	mov    0x38(%rsp),%r10
 4e8f1de:	mov    $0x1,%ecx
 4e8f1e3:	mov    %eax,%edx
 4e8f1e5:	shr    $0x6,%edx
 4e8f1e8:	shlx   %rax,%rcx,%rcx
 4e8f1ed:	or     %rcx,(%r10,%rdx,8)
 4e8f1f1:	jmp    4e8effd <executable_benchmark_references+0x8dd>
 4e8f1f6:	mov    0x138(%rsp),%eax
 4e8f1fd:	cmp    0x13c(%rsp),%eax
 4e8f204:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8f20a:	cmpl   $0x0,0x90(%rsp)
 4e8f212:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f218:	cmpl   $0x0,0xe0(%rsp)
 4e8f220:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f226:	mov    0xe8(%rsp),%rcx
 4e8f22e:	movl   $0x0,(%rcx,%rax,4)
 4e8f235:	mov    0xf0(%rsp),%rcx
 4e8f23d:	movl   $0x0,(%rcx,%rax,4)
 4e8f244:	mov    0xf8(%rsp),%rcx
 4e8f24c:	movq   $0x0,(%rcx,%rax,8)
 4e8f254:	mov    0x100(%rsp),%rcx
 4e8f25c:	movq   $0x0,(%rcx,%rax,8)
 4e8f264:	mov    0x108(%rsp),%rcx
 4e8f26c:	movb   $0x22,(%rcx,%rax,1)
 4e8f270:	mov    0x110(%rsp),%rcx
 4e8f278:	movb   $0x0,(%rcx,%rax,1)
 4e8f27c:	jmp    4e8efbb <executable_benchmark_references+0x89b>
 4e8f281:	mov    0x138(%rsp),%eax
 4e8f288:	cmp    0x13c(%rsp),%eax
 4e8f28f:	je     4e8f2fb <executable_benchmark_references+0xbdb>
 4e8f291:	cmp    0x90(%rsp),%esi
 4e8f298:	jae    4e8f319 <executable_benchmark_references+0xbf9>
 4e8f29a:	cmpl   $0x0,0xe0(%rsp)
 4e8f2a2:	je     4e8f319 <executable_benchmark_references+0xbf9>
 4e8f2a4:	mov    0xe8(%rsp),%rcx
 4e8f2ac:	mov    %esi,(%rcx,%rax,4)
 4e8f2af:	mov    0xf0(%rsp),%rcx
 4e8f2b7:	movl   $0x0,(%rcx,%rax,4)
 4e8f2be:	mov    0xf8(%rsp),%rcx
 4e8f2c6:	movq   $0x0,(%rcx,%rax,8)
 4e8f2ce:	mov    0x100(%rsp),%rcx
 4e8f2d6:	movq   $0x0,(%rcx,%rax,8)
 4e8f2de:	mov    0x108(%rsp),%rcx
 4e8f2e6:	movb   $0x10,(%rcx,%rax,1)
 4e8f2ea:	mov    0x110(%rsp),%rcx
 4e8f2f2:	movb   $0x6,(%rcx,%rax,1)
 4e8f2f6:	jmp    4e8efbb <executable_benchmark_references+0x89b>
 4e8f2fb:	cmpl   $0x0,0x1b0(%rsp)
 4e8f303:	jne    4e8fa6b <executable_benchmark_references+0x134b>
 4e8f309:	movl   $0x1,0x1b0(%rsp)
 4e8f314:	jmp    4e8fa6b <executable_benchmark_references+0x134b>
 4e8f319:	cmpl   $0x0,0x1b0(%rsp)
 4e8f321:	jne    4e8fa6b <executable_benchmark_references+0x134b>
 4e8f327:	movl   $0x2,0x1b0(%rsp)
 4e8f332:	jmp    4e8fa6b <executable_benchmark_references+0x134b>
 4e8f337:	mov    0x28(%rsp),%r13
 4e8f33c:	movq   $0x0,0x20(%rsp)
 4e8f345:	test   %cl,%cl
 4e8f347:	je     4e8fa79 <executable_benchmark_references+0x1359>
 4e8f34d:	mov    0x58(%rsp),%rax
 4e8f352:	mov    0x40(%rsp),%rcx
 4e8f357:	lea    0x1c0(%rsp),%rbx
 4e8f35f:	vpxor  %xmm0,%xmm0,%xmm0
 4e8f363:	mov    %rax,0x340(%rcx)
 4e8f36a:	mov    0x38(%rsp),%rax
 4e8f36f:	movw   $0x1,0x12(%rcx)
 4e8f375:	mov    %rax,0x40(%rcx)
 4e8f379:	mov    0x50(%rsp),%rax
 4e8f37e:	mov    %r12,0x98(%rcx)
 4e8f385:	mov    %r15,0x70(%rcx)
 4e8f389:	movq   $0x42,0x318(%rcx)
 4e8f394:	movq   $0x400000,0x8(%rax)
 4e8f39c:	movq   $0x4c000,0x3f0(%rax)
 4e8f3a7:	movq   $0x4000,0x990(%rax)
 4e8f3b2:	movq   $0x50000,0x1f18(%rax)
 4e8f3bd:	xor    %eax,%eax
 4e8f3bf:	vmovdqa64 %zmm0,0x300(%rsp)
 4e8f3c7:	jmp    4e8f425 <executable_benchmark_references+0xd05>
 4e8f3c9:	lea    0x1c0(%rsp),%rbx
 4e8f3d1:	mov    $0x1,%edi
 4e8f3d6:	mov    %rbx,%rsi
 4e8f3d9:	vzeroupper
 4e8f3dc:	call   56c5bf0 <clock_gettime>
 4e8f3e1:	vmovdqa 0x1c0(%rsp),%xmm0
 4e8f3ea:	vpsubq 0x280(%rsp),%xmm0,%xmm0
 4e8f3f3:	vmovq  %xmm0,%rax
 4e8f3f8:	vpextrq $0x1,%xmm0,%rcx
 4e8f3fe:	imul   $0x3b9aca00,%rax,%rax
 4e8f405:	add    %rax,%rcx
 4e8f408:	mov    0x1e8(%rsp),%rax
 4e8f410:	mov    %rcx,0x360(%rsp,%rax,8)
 4e8f418:	inc    %rax
 4e8f41b:	cmp    $0xb,%rax
 4e8f41f:	je     4e8fc66 <executable_benchmark_references+0x1546>
 4e8f425:	mov    $0x1,%edi
 4e8f42a:	mov    %rbx,%rsi
 4e8f42d:	mov    %rax,0x1e8(%rsp)
 4e8f435:	vzeroupper
 4e8f438:	call   56c5bf0 <clock_gettime>
 4e8f43d:	vmovdqa 0x1c0(%rsp),%xmm0
 4e8f446:	mov    0x138(%rsp),%esi
 4e8f44d:	mov    0x40(%rsp),%r9
 4e8f452:	mov    0x50(%rsp),%r10
 4e8f457:	mov    $0xfffffffa,%r11d
 4e8f45d:	vmovdqa %xmm0,0x280(%rsp)
 4e8f466:	cmp    $0x2,%esi
 4e8f469:	jb     4e8f3c9 <executable_benchmark_references+0xca9>
 4e8f46f:	movl   $0x0,0x64(%rsp)
 4e8f477:	mov    0xe4(%rsp),%ecx
 4e8f47e:	vmovdqa -0x4313216(%rip),%xmm0        # b7c270 <executable_class_most_log2+0x10>
 4e8f486:	mov    $0x7fffffff,%edx
 4e8f48b:	lea    -0x3(%rcx),%eax
 4e8f48e:	cmp    $0x7fffffff,%eax
 4e8f493:	cmovae %edx,%eax
 4e8f496:	cmp    $0x4,%ecx
 4e8f499:	mov    $0x0,%ecx
 4e8f49e:	cmovb  %ecx,%eax
 4e8f4a1:	vmovdqa %xmm0,0x1c0(%rsp)
 4e8f4aa:	cmp    $0x2,%esi
 4e8f4ad:	jb     4e8fa37 <executable_benchmark_references+0x1317>
 4e8f4b3:	mov    0xf8(%rsp),%r8
 4e8f4bb:	mov    0x98(%rsp),%r14
 4e8f4c3:	movzbl 0x12(%r9),%edx
 4e8f4c8:	mov    0xf0(%rsp),%rcx
 4e8f4d0:	movzbl 0x13(%r9),%edi
 4e8f4d5:	mov    0x118(%rsp),%r15
 4e8f4dd:	mov    0x130(%rsp),%rbx
 4e8f4e5:	mov    0x340(%r9),%r13
 4e8f4ec:	vpbroadcastd %eax,%zmm4
 4e8f4f2:	mov    $0x1,%r12d
 4e8f4f8:	mov    %esi,0x1bc(%rsp)
 4e8f4ff:	vmovdqa64 %zmm4,0x3c0(%rsp)
 4e8f507:	mov    %r8,0x1e0(%rsp)
 4e8f50f:	mov    %r14,0x1f0(%rsp)
 4e8f517:	mov    0xd8(%rsp),%r8
 4e8f51f:	mov    0x1e0(%r9),%r14
 4e8f526:	mov    %dl,0x37(%rsp)
 4e8f52a:	mov    0x8(%r10),%rdx
 4e8f52e:	mov    %rcx,0x1f8(%rsp)
 4e8f536:	mov    %dil,0x36(%rsp)
 4e8f53b:	mov    %r8,0x1d8(%rsp)
 4e8f543:	mov    %rdx,0x1d0(%rsp)
 4e8f54b:	jmp    4e8f5ab <executable_benchmark_references+0xe8b>
 4e8f54d:	nopl   (%rax)
 4e8f550:	andn   %ecx,%r8d,%r8d
 4e8f555:	lea    0x300(%rsp),%rax
 4e8f55d:	mov    %r9,%rsi
 4e8f560:	lea    0x78(%rsp),%rdi
 4e8f565:	lea    0x1c0(%rsp),%r9
 4e8f56d:	mov    %r10,%rdx
 4e8f570:	mov    %r12d,%ecx
 4e8f573:	mov    %rax,(%rsp)
 4e8f577:	vzeroupper
 4e8f57a:	call   4ea22c0 <executable_resolve_others>
 4e8f57f:	vmovdqa64 0x3c0(%rsp),%zmm4
 4e8f587:	mov    0x50(%rsp),%r10
 4e8f58c:	mov    0x40(%rsp),%r9
 4e8f591:	mov    $0xfffffffa,%r11d
 4e8f597:	mov    0x1bc(%rsp),%esi
 4e8f59e:	add    $0x10,%r12d
 4e8f5a2:	cmp    %esi,%r12d
 4e8f5a5:	jae    4e8fa37 <executable_benchmark_references+0x1317>
 4e8f5ab:	mov    %esi,%ecx
 4e8f5ad:	sub    %r12d,%ecx
 4e8f5b0:	mov    $0xffffffff,%edi
 4e8f5b5:	mov    $0xffff,%eax
 4e8f5ba:	mov    %r12d,%r12d
 4e8f5bd:	shlx   %ecx,%edi,%edx
 4e8f5c2:	cmp    $0x10,%ecx
 4e8f5c5:	not    %edx
 4e8f5c7:	cmovae %eax,%edx
 4e8f5ca:	cmpb   $0x0,0x37(%rsp)
 4e8f5cf:	je     4e8f62b <executable_benchmark_references+0xf0b>
 4e8f5d1:	mov    0x40(%r9),%rsi
 4e8f5d5:	mov    0x318(%r9),%r8
 4e8f5dc:	mov    %r12d,%edi
 4e8f5df:	shr    $0x6,%edi
 4e8f5e2:	mov    %r12d,%ecx
 4e8f5e5:	cmp    %r8,%rdi
 4e8f5e8:	jae    4e8f600 <executable_benchmark_references+0xee0>
 4e8f5ea:	shrx   %r12,(%rsi,%rdi,8),%rax
 4e8f5f0:	and    $0x3f,%ecx
 4e8f5f3:	cmp    $0x31,%ecx
 4e8f5f6:	jae    4e8f60a <executable_benchmark_references+0xeea>
 4e8f5f8:	jmp    4e8f624 <executable_benchmark_references+0xf04>
 4e8f5fa:	nopw   0x0(%rax,%rax,1)
 4e8f600:	xor    %eax,%eax
 4e8f602:	and    $0x3f,%ecx
 4e8f605:	cmp    $0x31,%ecx
 4e8f608:	jb     4e8f624 <executable_benchmark_references+0xf04>
 4e8f60a:	lea    0x1(%rdi),%r9
 4e8f60e:	cmp    %r8,%r9
 4e8f611:	jae    4e8f61f <executable_benchmark_references+0xeff>
 4e8f613:	neg    %cl
 4e8f615:	shlx   %rcx,0x8(%rsi,%rdi,8),%rcx
 4e8f61c:	or     %rcx,%rax
 4e8f61f:	mov    0x40(%rsp),%r9
 4e8f624:	movzwl %dx,%edi
 4e8f627:	and    %eax,%edi
 4e8f629:	not    %edi
 4e8f62b:	mov    0x1f8(%rsp),%rax
 4e8f633:	kmovd  %edx,%k1
 4e8f637:	vpxor  %xmm1,%xmm1,%xmm1
 4e8f63b:	cmpb   $0x2,0x36(%rsp)
 4e8f640:	vmovdqu32 (%rax,%r12,4),%zmm0{%k1}{z}
 4e8f647:	mov    0x1f0(%rsp),%rax
 4e8f64f:	vpcmpltud %zmm4,%zmm0,%k2
 4e8f656:	vptestmd %zmm0,%zmm0,%k0{%k2}
 4e8f65c:	kandw  %k1,%k0,%k1
 4e8f660:	kmovq  %k1,%k2
 4e8f665:	kmovd  %k1,%r8d
 4e8f669:	vpgatherdd (%rax,%zmm0,1),%zmm1{%k2}
 4e8f670:	vpandd -0x4314052(%rip){1to16},%zmm1,%zmm1        # b7b628 <link_program_emit_worker.forms+0x30>
 4e8f67a:	vpaddd -0x4314064(%rip){1to16},%zmm1,%zmm1        # b7b620 <link_program_emit_worker.forms+0x28>
 4e8f684:	vpcmpltud -0x431406b(%rip){1to16},%zmm1,%k0{%k1}        # b7b624 <link_program_emit_worker.forms+0x2c>
 4e8f68f:	kmovd  %k0,%eax
 4e8f693:	mov    %eax,0x48(%rsp)
 4e8f697:	jne    4e8f6d0 <executable_benchmark_references+0xfb0>
 4e8f699:	mov    %r8d,0x74(%rsp)
 4e8f69e:	mov    0x48(%r9),%rax
 4e8f6a2:	mov    0x318(%r9),%r8
 4e8f6a9:	mov    %r12d,%r11d
 4e8f6ac:	shr    $0x6,%r11d
 4e8f6b0:	mov    %r12d,%r10d
 4e8f6b3:	cmp    %r8,%r11
 4e8f6b6:	jae    4e8f6e0 <executable_benchmark_references+0xfc0>
 4e8f6b8:	shrx   %r12,(%rax,%r11,8),%rsi
 4e8f6be:	and    $0x3f,%r10d
 4e8f6c2:	cmp    $0x31,%r10d
 4e8f6c6:	jae    4e8f6ec <executable_benchmark_references+0xfcc>
 4e8f6c8:	jmp    4e8f704 <executable_benchmark_references+0xfe4>
 4e8f6ca:	nopw   0x0(%rax,%rax,1)
 4e8f6d0:	mov    $0xffff,%si
 4e8f6d4:	movzwl %dx,%ecx
 4e8f6d7:	xor    %eax,%eax
 4e8f6d9:	jmp    4e8f76e <executable_benchmark_references+0x104e>
 4e8f6de:	xchg   %ax,%ax
 4e8f6e0:	xor    %esi,%esi
 4e8f6e2:	and    $0x3f,%r10d
 4e8f6e6:	cmp    $0x31,%r10d
 4e8f6ea:	jb     4e8f704 <executable_benchmark_references+0xfe4>
 4e8f6ec:	lea    0x1(%r11),%rcx
 4e8f6f0:	cmp    %r8,%rcx
 4e8f6f3:	jae    4e8f704 <executable_benchmark_references+0xfe4>
 4e8f6f5:	mov    %r10d,%ecx
 4e8f6f8:	neg    %cl
 4e8f6fa:	shlx   %rcx,0x8(%rax,%r11,8),%rax
 4e8f701:	or     %rax,%rsi
 4e8f704:	movzwl %dx,%ecx
 4e8f707:	and    %ecx,%esi
 4e8f709:	je     4e8f72a <executable_benchmark_references+0x100a>
 4e8f70b:	mov    0x98(%r9),%rax
 4e8f712:	mov    %rax,0x38(%rsp)
 4e8f717:	cmp    %r8,%r11
 4e8f71a:	jae    4e8f732 <executable_benchmark_references+0x1012>
 4e8f71c:	shrx   %r12,(%rax,%r11,8),%rax
 4e8f722:	cmp    $0x31,%r10d
 4e8f726:	jae    4e8f73a <executable_benchmark_references+0x101a>
 4e8f728:	jmp    4e8f75a <executable_benchmark_references+0x103a>
 4e8f72a:	xor    %eax,%eax
 4e8f72c:	mov    $0xffff,%si
 4e8f730:	jmp    4e8f75e <executable_benchmark_references+0x103e>
 4e8f732:	xor    %eax,%eax
 4e8f734:	cmp    $0x31,%r10d
 4e8f738:	jb     4e8f75a <executable_benchmark_references+0x103a>
 4e8f73a:	lea    0x1(%r11),%r9
 4e8f73e:	cmp    %r8,%r9
 4e8f741:	jae    4e8f755 <executable_benchmark_references+0x1035>
 4e8f743:	mov    0x38(%rsp),%r8
 4e8f748:	neg    %r10b
 4e8f74b:	shlx   %r10,0x8(%r8,%r11,8),%r8
 4e8f752:	or     %r8,%rax
 4e8f755:	mov    0x40(%rsp),%r9
 4e8f75a:	and    %esi,%eax
 4e8f75c:	not    %esi
 4e8f75e:	mov    0x50(%rsp),%r10
 4e8f763:	mov    0x74(%rsp),%r8d
 4e8f768:	mov    $0xfffffffa,%r11d
 4e8f76e:	mov    %rsi,0x38(%rsp)
 4e8f773:	mov    0x48(%rsp),%esi
 4e8f777:	movzwl %r8w,%r8d
 4e8f77b:	andn   %r8d,%esi,%r8d
 4e8f780:	and    %edi,%r8d
 4e8f783:	cmp    %ecx,%r8d
 4e8f786:	jne    4e8f880 <executable_benchmark_references+0x1160>
 4e8f78c:	mov    0x1e0(%rsp),%r8
 4e8f794:	kmovd  %ecx,%k1
 4e8f798:	mov    %ecx,%edi
 4e8f79a:	mov    0x1d8(%rsp),%rcx
 4e8f7a2:	vpxor  %xmm1,%xmm1,%xmm1
 4e8f7a6:	vmovdqu64 (%r8,%r12,8),%zmm2{%k1}{z}
 4e8f7ad:	vpgatherdq (%rcx,%ymm0,8),%zmm1{%k1}
 4e8f7b4:	mov    %edi,0x48(%rsp)
 4e8f7b8:	shr    $0x8,%edi
 4e8f7bb:	vextracti64x4 $0x1,%zmm0,%ymm0
 4e8f7c2:	kmovd  %edi,%k1
 4e8f7c6:	andn   %edx,%eax,%edi
 4e8f7cb:	vmovdqu64 0x40(%r8,%r12,8),%zmm3{%k1}{z}
 4e8f7d3:	vpaddq %zmm1,%zmm2,%zmm1
 4e8f7d9:	vpxor  %xmm2,%xmm2,%xmm2
 4e8f7dd:	vpgatherdq (%rcx,%ymm0,8),%zmm2{%k1}
 4e8f7e4:	mov    0x38(%rsp),%rcx
 4e8f7e9:	kmovd  %edi,%k1
 4e8f7ed:	vpmovqd %zmm1,%ymm1
 4e8f7f3:	vpaddq %zmm2,%zmm3,%zmm0
 4e8f7f9:	and    %edx,%ecx
 4e8f7fb:	vpmovqd %zmm0,%ymm0
 4e8f801:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm0
 4e8f808:	vmovdqu32 %zmm0,(%rbx,%r12,4){%k1}
 4e8f80f:	kmovd  %ecx,%k1
 4e8f813:	mov    0x1d0(%rsp),%rcx
 4e8f81b:	vmovdqu32 (%r15,%r12,4),%zmm0{%k1}{z}
 4e8f822:	vptestmd %zmm0,%zmm0,%k0
 4e8f828:	ktestw %k1,%k0
 4e8f82c:	je     4e8f980 <executable_benchmark_references+0x1260>
 4e8f832:	kandw  %k1,%k0,%k0
 4e8f836:	kmovd  %k0,%edx
 4e8f83a:	movzwl %dx,%edx
 4e8f83d:	jmp    4e8f85b <executable_benchmark_references+0x113b>
 4e8f83f:	nop
 4e8f840:	movslq (%rbx,%rsi,4),%rdi
 4e8f844:	add    %rcx,%rdi
 4e8f847:	mov    (%r15,%rsi,4),%esi
 4e8f84b:	blsr   %edx,%edx
 4e8f850:	mov    %rdi,0x0(%r13,%rsi,8)
 4e8f855:	je     4e8f980 <executable_benchmark_references+0x1260>
 4e8f85b:	mov    0x348(%r9),%rdi
 4e8f862:	xor    %esi,%esi
 4e8f864:	tzcnt  %edx,%esi
 4e8f868:	add    %r12d,%esi
 4e8f86b:	test   %rdi,%rdi
 4e8f86e:	je     4e8f840 <executable_benchmark_references+0x1120>
 4e8f870:	mov    (%rdi,%rsi,8),%rdi
 4e8f874:	test   %rdi,%rdi
 4e8f877:	jne    4e8f847 <executable_benchmark_references+0x1127>
 4e8f879:	jmp    4e8f840 <executable_benchmark_references+0x1120>
 4e8f87b:	nopl   0x0(%rax,%rax,1)
 4e8f880:	mov    0x38(%rsp),%rsi
 4e8f885:	test   %r8d,%r8d
 4e8f888:	je     4e8f550 <executable_benchmark_references+0xe30>
 4e8f88e:	mov    0x1e0(%rsp),%rdi
 4e8f896:	mov    %ecx,0x48(%rsp)
 4e8f89a:	mov    0x1d8(%rsp),%rcx
 4e8f8a2:	kmovd  %r8d,%k1
 4e8f8a7:	mov    %r8d,%edx
 4e8f8aa:	vpxor  %xmm1,%xmm1,%xmm1
 4e8f8ae:	shr    $0x8,%edx
 4e8f8b1:	and    %r8d,%esi
 4e8f8b4:	vmovdqu64 (%rdi,%r12,8),%zmm2{%k1}{z}
 4e8f8bb:	vpgatherdq (%rcx,%ymm0,8),%zmm1{%k1}
 4e8f8c2:	kmovd  %edx,%k1
 4e8f8c6:	vextracti64x4 $0x1,%zmm0,%ymm0
 4e8f8cd:	andn   %r8d,%eax,%edx
 4e8f8d2:	vmovdqu64 0x40(%rdi,%r12,8),%zmm3{%k1}{z}
 4e8f8da:	vpaddq %zmm1,%zmm2,%zmm1
 4e8f8e0:	vpxor  %xmm2,%xmm2,%xmm2
 4e8f8e4:	vpgatherdq (%rcx,%ymm0,8),%zmm2{%k1}
 4e8f8eb:	kmovd  %edx,%k1
 4e8f8ef:	mov    0x1d0(%rsp),%rcx
 4e8f8f7:	vpmovqd %zmm1,%ymm1
 4e8f8fd:	vpaddq %zmm2,%zmm3,%zmm0
 4e8f903:	vpmovqd %zmm0,%ymm0
 4e8f909:	vinserti64x4 $0x1,%ymm0,%zmm1,%zmm0
 4e8f910:	vmovdqu32 %zmm0,(%rbx,%r12,4){%k1}
 4e8f917:	kmovd  %esi,%k1
 4e8f91b:	vmovdqu32 (%r15,%r12,4),%zmm0{%k1}{z}
 4e8f922:	vptestmd %zmm0,%zmm0,%k0
 4e8f928:	ktestw %k1,%k0
 4e8f92c:	je     4e8f9e0 <executable_benchmark_references+0x12c0>
 4e8f932:	kandw  %k1,%k0,%k0
 4e8f936:	kmovd  %k0,%edx
 4e8f93a:	movzwl %dx,%edx
 4e8f93d:	jmp    4e8f95b <executable_benchmark_references+0x123b>
 4e8f93f:	nop
 4e8f940:	movslq (%rbx,%rsi,4),%rdi
 4e8f944:	add    %rcx,%rdi
 4e8f947:	mov    (%r15,%rsi,4),%esi
 4e8f94b:	blsr   %edx,%edx
 4e8f950:	mov    %rdi,0x0(%r13,%rsi,8)
 4e8f955:	je     4e8f9e0 <executable_benchmark_references+0x12c0>
 4e8f95b:	mov    0x348(%r9),%rdi
 4e8f962:	xor    %esi,%esi
 4e8f964:	tzcnt  %edx,%esi
 4e8f968:	add    %r12d,%esi
 4e8f96b:	test   %rdi,%rdi
 4e8f96e:	je     4e8f940 <executable_benchmark_references+0x1220>
 4e8f970:	mov    (%rdi,%rsi,8),%rdi
 4e8f974:	test   %rdi,%rdi
 4e8f977:	jne    4e8f947 <executable_benchmark_references+0x1227>
 4e8f979:	jmp    4e8f940 <executable_benchmark_references+0x1220>
 4e8f97b:	nopl   0x0(%rax,%rax,1)
 4e8f980:	and    0x48(%rsp),%eax
 4e8f984:	je     4e8f597 <executable_benchmark_references+0xe77>
 4e8f98a:	nopw   0x0(%rax,%rax,1)
 4e8f990:	xor    %ecx,%ecx
 4e8f992:	tzcnt  %eax,%ecx
 4e8f996:	mov    0x4b0(%r10),%esi
 4e8f99d:	add    %r12d,%ecx
 4e8f9a0:	mov    (%rbx,%rcx,4),%edx
 4e8f9a3:	mov    (%r15,%rcx,4),%ecx
 4e8f9a7:	sub    %edx,%esi
 4e8f9a9:	sub    0x3d0(%r10),%rdx
 4e8f9b0:	blsr   %eax,%eax
 4e8f9b5:	lea    (%r11,%rsi,1),%esi
 4e8f9b9:	lea    (%rsi,%rcx,8),%ecx
 4e8f9bc:	movw   $0x25ff,(%r14,%rdx,1)
 4e8f9c3:	mov    %ecx,0x2(%r14,%rdx,1)
 4e8f9c8:	movw   $0x9066,0x6(%r14,%rdx,1)
 4e8f9d0:	jne    4e8f990 <executable_benchmark_references+0x1270>
 4e8f9d2:	jmp    4e8f597 <executable_benchmark_references+0xe77>
 4e8f9d7:	nopw   0x0(%rax,%rax,1)
 4e8f9e0:	mov    0x48(%rsp),%ecx
 4e8f9e4:	and    %r8d,%eax
 4e8f9e7:	je     4e8f550 <executable_benchmark_references+0xe30>
 4e8f9ed:	nopl   (%rax)
 4e8f9f0:	xor    %edx,%edx
 4e8f9f2:	tzcnt  %eax,%edx
 4e8f9f6:	mov    0x4b0(%r10),%edi
 4e8f9fd:	add    %r12d,%edx
 4e8fa00:	mov    (%rbx,%rdx,4),%esi
 4e8fa03:	mov    (%r15,%rdx,4),%edx
 4e8fa07:	sub    %esi,%edi
 4e8fa09:	sub    0x3d0(%r10),%rsi
 4e8fa10:	blsr   %eax,%eax
 4e8fa15:	lea    (%r11,%rdi,1),%edi
 4e8fa19:	lea    (%rdi,%rdx,8),%edx
 4e8fa1c:	movw   $0x25ff,(%r14,%rsi,1)
 4e8fa23:	mov    %edx,0x2(%r14,%rsi,1)
 4e8fa28:	movw   $0x9066,0x6(%r14,%rsi,1)
 4e8fa30:	jne    4e8f9f0 <executable_benchmark_references+0x12d0>
 4e8fa32:	jmp    4e8f550 <executable_benchmark_references+0xe30>
 4e8fa37:	mov    0x64(%rsp),%eax
 4e8fa3b:	inc    %eax
 4e8fa3d:	cmp    $0x10,%eax
 4e8fa40:	je     4e8f3c9 <executable_benchmark_references+0xca9>
 4e8fa46:	mov    0x138(%rsp),%esi
 4e8fa4d:	mov    %eax,0x64(%rsp)
 4e8fa51:	jmp    4e8f477 <executable_benchmark_references+0xd57>
 4e8fa56:	cmpl   $0x0,0x1b0(%rsp)
 4e8fa5e:	jne    4e8fa6b <executable_benchmark_references+0x134b>
 4e8fa60:	movl   $0x3,0x1b0(%rsp)
 4e8fa6b:	mov    0x28(%rsp),%r13
 4e8fa70:	movq   $0x0,0x20(%rsp)
 4e8fa79:	cmp    %fs:0xffffffffffffc740,%r13
 4e8fa82:	ja     4e8ea3f <executable_benchmark_references+0x31f>
 4e8fa88:	mov    0x200(%rsp),%rdi
 4e8fa90:	mov    %r13,%fs:0xffffffffffffc740
 4e8fa99:	test   %rdi,%rdi
 4e8fa9c:	je     4e8fb62 <executable_benchmark_references+0x1442>
 4e8faa2:	cmpb   $0x1,0x249(%rsp)
 4e8faaa:	jne    4e8faf1 <executable_benchmark_references+0x13d1>
 4e8faac:	sub    0x218(%rsp),%rdi
 4e8fab4:	movabs $0xffffef0000000000,%rbx
 4e8fabe:	lea    0x7b8abbb(%rip),%r14        # ca1a680 <arena_slots>
 4e8fac5:	add    %rdi,%rbx
 4e8fac8:	shr    $0x22,%rbx
 4e8facc:	mov    (%r14,%rbx,8),%rax
 4e8fad0:	mov    0x238(%rsp),%rsi
 4e8fad8:	cmp    %rsi,%rax
 4e8fadb:	cmova  %rax,%rsi
 4e8fadf:	vzeroupper
 4e8fae2:	call   3272590 <munmap>
 4e8fae7:	movq   $0x0,(%r14,%rbx,8)
 4e8faef:	jmp    4e8fb62 <executable_benchmark_references+0x1442>
 4e8faf1:	movzbl 0x24a(%rsp),%ebx
 4e8faf9:	test   %rbx,%rbx
 4e8fafc:	je     4e8fb45 <executable_benchmark_references+0x1425>
 4e8fafe:	sub    0x218(%rsp),%rdi
 4e8fb06:	mov    0x238(%rsp),%rsi
 4e8fb0e:	lea    -0x1(%rbx),%eax
 4e8fb11:	lea    0x7b92b70(%rip),%r15        # ca22688 <arena_warm>
 4e8fb18:	lea    (%rax,%rax,2),%r14
 4e8fb1c:	shl    $0x4,%r14
 4e8fb20:	vzeroupper
 4e8fb23:	call   3272590 <munmap>
 4e8fb28:	dec    %bl
 4e8fb2a:	mov    $0xfffffffe,%eax
 4e8fb2f:	movq   $0x0,0x18(%r14,%r15,1)
 4e8fb38:	mov    %ebx,%ecx
 4e8fb3a:	rol    %cl,%eax
 4e8fb3c:	lock and %eax,0x7b92b49(%rip)        # ca2268c <arena_warm+0x4>
 4e8fb43:	jmp    4e8fb62 <executable_benchmark_references+0x1442>
 4e8fb45:	mov    0x238(%rsp),%rsi
 4e8fb4d:	test   %rsi,%rsi
 4e8fb50:	je     4e8fb62 <executable_benchmark_references+0x1442>
 4e8fb52:	sub    0x218(%rsp),%rdi
 4e8fb5a:	vzeroupper
 4e8fb5d:	call   3272590 <munmap>
 4e8fb62:	mov    0x298(%rsp),%rdi
 4e8fb6a:	vpxor  %xmm0,%xmm0,%xmm0
 4e8fb6e:	vmovdqu64 %zmm0,0x228(%rsp)
 4e8fb79:	vmovdqa64 %zmm0,0x200(%rsp)
 4e8fb81:	test   %rdi,%rdi
 4e8fb84:	je     4e8fc4f <executable_benchmark_references+0x152f>
 4e8fb8a:	cmpb   $0x1,0x2e1(%rsp)
 4e8fb92:	jne    4e8fbd9 <executable_benchmark_references+0x14b9>
 4e8fb94:	sub    0x2b0(%rsp),%rdi
 4e8fb9c:	movabs $0xffffef0000000000,%rbx
 4e8fba6:	lea    0x7b8aad3(%rip),%r14        # ca1a680 <arena_slots>
 4e8fbad:	add    %rdi,%rbx
 4e8fbb0:	shr    $0x22,%rbx
 4e8fbb4:	mov    (%r14,%rbx,8),%rax
 4e8fbb8:	mov    0x2d0(%rsp),%rsi
 4e8fbc0:	cmp    %rsi,%rax
 4e8fbc3:	cmova  %rax,%rsi
 4e8fbc7:	vzeroupper
 4e8fbca:	call   3272590 <munmap>
 4e8fbcf:	movq   $0x0,(%r14,%rbx,8)
 4e8fbd7:	jmp    4e8fc4f <executable_benchmark_references+0x152f>
 4e8fbd9:	movzbl 0x2e2(%rsp),%eax
 4e8fbe1:	test   %rax,%rax
 4e8fbe4:	je     4e8fc32 <executable_benchmark_references+0x1512>
 4e8fbe6:	sub    0x2b0(%rsp),%rdi
 4e8fbee:	mov    0x2d0(%rsp),%rsi
 4e8fbf6:	dec    %eax
 4e8fbf8:	lea    0x7b92a89(%rip),%r14        # ca22688 <arena_warm>
 4e8fbff:	lea    (%rax,%rax,2),%rbx
 4e8fc03:	shl    $0x4,%rbx
 4e8fc07:	vzeroupper
 4e8fc0a:	call   3272590 <munmap>
 4e8fc0f:	movq   $0x0,0x18(%rbx,%r14,1)
 4e8fc18:	mov    $0xfffffffe,%eax
 4e8fc1d:	movzbl 0x2e2(%rsp),%ecx
 4e8fc25:	dec    %cl
 4e8fc27:	rol    %cl,%eax
 4e8fc29:	lock and %eax,0x7b92a5c(%rip)        # ca2268c <arena_warm+0x4>
 4e8fc30:	jmp    4e8fc4f <executable_benchmark_references+0x152f>
 4e8fc32:	mov    0x2d0(%rsp),%rsi
 4e8fc3a:	test   %rsi,%rsi
 4e8fc3d:	je     4e8fc4f <executable_benchmark_references+0x152f>
 4e8fc3f:	sub    0x2b0(%rsp),%rdi
 4e8fc47:	vzeroupper
 4e8fc4a:	call   3272590 <munmap>
 4e8fc4f:	mov    0x20(%rsp),%rax
 4e8fc54:	lea    -0x28(%rbp),%rsp
 4e8fc58:	pop    %rbx
 4e8fc59:	pop    %r12
 4e8fc5b:	pop    %r13
 4e8fc5d:	pop    %r14
 4e8fc5f:	pop    %r15
 4e8fc61:	pop    %rbp
 4e8fc62:	vzeroupper
 4e8fc65:	ret
 4e8fc66:	mov    0x138(%rsp),%eax
 4e8fc6d:	cmp    $0x2,%rax
 4e8fc71:	jb     4e8fc96 <executable_benchmark_references+0x1576>
 4e8fc73:	mov    0x130(%rsp),%rcx
 4e8fc7b:	mov    0x28(%rsp),%r13
 4e8fc80:	cmp    $0x9,%eax
 4e8fc83:	jae    4e8fca2 <executable_benchmark_references+0x1582>
 4e8fc85:	mov    0x58(%rsp),%r8
 4e8fc8a:	mov    $0x1,%edx
 4e8fc8f:	xor    %ebx,%ebx
 4e8fc91:	jmp    4e8fe0a <executable_benchmark_references+0x16ea>
 4e8fc96:	mov    0x28(%rsp),%r13
 4e8fc9b:	xor    %ebx,%ebx
 4e8fc9d:	jmp    4e8fe1c <executable_benchmark_references+0x16fc>
 4e8fca2:	lea    -0x1(%rax),%rsi
 4e8fca6:	cmp    $0x21,%eax
 4e8fca9:	jae    4e8fcb9 <executable_benchmark_references+0x1599>
 4e8fcab:	mov    0x58(%rsp),%r8
 4e8fcb0:	xor    %edi,%edi
 4e8fcb2:	xor    %ebx,%ebx
 4e8fcb4:	jmp    4e8fdab <executable_benchmark_references+0x168b>
 4e8fcb9:	mov    0x58(%rsp),%r9
 4e8fcbe:	mov    %rsi,%rdi
 4e8fcc1:	and    $0xffffffffffffffe0,%rdi
 4e8fcc5:	vpxor  %xmm0,%xmm0,%xmm0
 4e8fcc9:	xor    %r8d,%r8d
 4e8fccc:	vpxor  %xmm1,%xmm1,%xmm1
 4e8fcd0:	vpxor  %xmm2,%xmm2,%xmm2
 4e8fcd4:	vpxor  %xmm3,%xmm3,%xmm3
 4e8fcd8:	lea    0x1(%rdi),%rdx
 4e8fcdc:	vpmovzxdq 0x4(%rcx,%r8,4),%zmm4
 4e8fce7:	vpmovzxdq 0x24(%rcx,%r8,4),%zmm5
 4e8fcf2:	vpmovzxdq 0x44(%rcx,%r8,4),%zmm6
 4e8fcfd:	vpmovzxdq 0x64(%rcx,%r8,4),%zmm7
 4e8fd08:	vpaddq 0x8(%r9,%r8,8),%zmm0,%zmm0
 4e8fd13:	vpaddq 0x48(%r9,%r8,8),%zmm1,%zmm1
 4e8fd1e:	vpaddq 0x88(%r9,%r8,8),%zmm2,%zmm2
 4e8fd29:	vpaddq 0xc8(%r9,%r8,8),%zmm3,%zmm3
 4e8fd34:	add    $0x20,%r8
 4e8fd38:	vpaddq %zmm4,%zmm0,%zmm0
 4e8fd3e:	vpaddq %zmm5,%zmm1,%zmm1
 4e8fd44:	vpaddq %zmm6,%zmm2,%zmm2
 4e8fd4a:	vpaddq %zmm7,%zmm3,%zmm3
 4e8fd50:	cmp    %r8,%rdi
 4e8fd53:	jne    4e8fcdc <executable_benchmark_references+0x15bc>
 4e8fd55:	vpaddq %zmm0,%zmm1,%zmm0
 4e8fd5b:	vpaddq %zmm0,%zmm2,%zmm0
 4e8fd61:	vpaddq %zmm0,%zmm3,%zmm0
 4e8fd67:	vextracti64x4 $0x1,%zmm0,%ymm1
 4e8fd6e:	vpaddq %zmm1,%zmm0,%zmm0
 4e8fd74:	vextracti128 $0x1,%ymm0,%xmm1
 4e8fd7a:	vpaddq %xmm1,%xmm0,%xmm0
 4e8fd7e:	vpshufd $0xee,%xmm0,%xmm1
 4e8fd83:	vpaddq %xmm1,%xmm0,%xmm0
 4e8fd87:	vmovq  %xmm0,%rbx
 4e8fd8c:	cmp    %rdi,%rsi
 4e8fd8f:	jne    4e8fd9b <executable_benchmark_references+0x167b>
 4e8fd91:	mov    0x28(%rsp),%r13
 4e8fd96:	jmp    4e8fe1c <executable_benchmark_references+0x16fc>
 4e8fd9b:	mov    0x58(%rsp),%r8
 4e8fda0:	mov    0x28(%rsp),%r13
 4e8fda5:	test   $0x18,%sil
 4e8fda9:	je     4e8fe0a <executable_benchmark_references+0x16ea>
 4e8fdab:	mov    %rsi,%r9
 4e8fdae:	and    $0xfffffffffffffff8,%r9
 4e8fdb2:	vmovq  %rbx,%xmm0
 4e8fdb7:	lea    0x1(%r9),%rdx
 4e8fdbb:	vpmovzxdq 0x4(%rcx,%rdi,4),%zmm1
 4e8fdc6:	vpaddq 0x8(%r8,%rdi,8),%zmm0,%zmm0
 4e8fdd1:	add    $0x8,%rdi
 4e8fdd5:	vpaddq %zmm1,%zmm0,%zmm0
 4e8fddb:	cmp    %rdi,%r9
 4e8fdde:	jne    4e8fdbb <executable_benchmark_references+0x169b>
 4e8fde0:	vextracti64x4 $0x1,%zmm0,%ymm1
 4e8fde7:	vpaddq %zmm1,%zmm0,%zmm0
 4e8fded:	vextracti128 $0x1,%ymm0,%xmm1
 4e8fdf3:	vpaddq %xmm1,%xmm0,%xmm0
 4e8fdf7:	vpshufd $0xee,%xmm0,%xmm1
 4e8fdfc:	vpaddq %xmm1,%xmm0,%xmm0
 4e8fe00:	vmovq  %xmm0,%rbx
 4e8fe05:	cmp    %r9,%rsi
 4e8fe08:	je     4e8fe1c <executable_benchmark_references+0x16fc>
 4e8fe0a:	mov    (%rcx,%rdx,4),%esi
 4e8fe0d:	add    (%r8,%rdx,8),%rbx
 4e8fe11:	inc    %rdx
 4e8fe14:	add    %rsi,%rbx
 4e8fe17:	cmp    %rdx,%rax
 4e8fe1a:	jne    4e8fe0a <executable_benchmark_references+0x16ea>
 4e8fe1c:	mov    0x68(%rsp),%eax
 4e8fe20:	lea    -0x43178af(%rip),%rcx        # b78578 <executable_benchmark_reference_kinds.rel>
 4e8fe27:	lea    -0x430e22a(%rip),%r15        # b81c04 <executable_class_flags+0x5564>
 4e8fe2e:	lea    -0x4313199(%rip),%rdx        # b7cc9c <executable_class_flags+0x5fc>
 4e8fe35:	lea    -0x430e226(%rip),%r12        # b81c16 <executable_class_flags+0x5576>
 4e8fe3c:	lea    0x360(%rsp),%rdi
 4e8fe44:	mov    $0xb,%esi
 4e8fe49:	movslq (%rcx,%rax,4),%r14
 4e8fe4d:	lea    -0x430e25c(%rip),%rax        # b81bf8 <executable_class_flags+0x5558>
 4e8fe54:	add    %rcx,%r14
 4e8fe57:	cmpl   $0x1,0x6c(%rsp)
 4e8fe5c:	lea    0xf6ed(%rip),%rcx        # 4e9f550 <executable_benchmark_compare>
 4e8fe63:	cmove  %rax,%r15
 4e8fe67:	cmpl   $0x0,0x300(%rsp)
 4e8fe6f:	sete   %al
 4e8fe72:	cmove  %rdx,%r12
 4e8fe76:	mov    $0x8,%edx
 4e8fe7b:	mov    %rax,0x20(%rsp)
 4e8fe80:	vzeroupper
 4e8fe83:	call   5670200 <qsort>
 4e8fe88:	vcvtusi2sdq 0x388(%rsp),%xmm15,%xmm0
 4e8fe90:	mov    0x70(%rsp),%edx
 4e8fe94:	lea    -0x430e2ec(%rip),%rdi        # b81baf <executable_class_flags+0x550f>
 4e8fe9b:	mov    $0x1,%al
 4e8fe9d:	mov    %r14,%rsi
 4e8fea0:	mov    %r15,%rcx
 4e8fea3:	mov    %rbx,%r8
 4e8fea6:	mov    %r12,%r9
 4e8fea9:	vmulsd -0x4315009(%rip),%xmm0,%xmm0        # b7aea8 <import_section_pattern_masks+0x168>
 4e8feb1:	call   5672650 <_IO_printf>
 4e8feb6:	cmp    %fs:0xffffffffffffc740,%r13
 4e8febf:	jbe    4e8fa88 <executable_benchmark_references+0x1368>
 4e8fec5:	jmp    4e8ea3f <executable_benchmark_references+0x31f>

Disassembly of section .init:

Disassembly of section .fini:

Disassembly of section .iplt:
