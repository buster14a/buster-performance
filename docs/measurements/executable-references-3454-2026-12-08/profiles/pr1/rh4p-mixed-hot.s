0000000004e91e60 t executable_benchmark_references
00000000039d9430 t executable_resolve_mixed
0000000004ea5870 t executable_resolve_mixed
00000000053fb670 t executable_resolve_mixed
00000000039d9beb t executable_resolve_named
0000000004ea602b t executable_resolve_named
00000000053fbe2b t executable_resolve_named
00000000039d9c83 t executable_resolve_refuse
0000000004ea60c3 t executable_resolve_refuse
00000000053fbec3 t executable_resolve_refuse

rf/compiler-rh4p:     file format elf64-x86-64


Disassembly of section .text:

0000000004ea5870 <executable_resolve_mixed>:
 4ea5870:	push   %rbp
 4ea5871:	push   %r15
 4ea5873:	push   %r14
 4ea5875:	push   %r13
 4ea5877:	push   %r12
 4ea5879:	push   %rbx
 4ea587a:	sub    $0x98,%rsp
 4ea5881:	mov    0x60(%rdi),%r10
 4ea5885:	mov    %r9d,%r11d
 4ea5888:	kmovd  %r9d,%k1
 4ea588d:	shr    $0x8,%r11d
 4ea5891:	vpxor  %xmm2,%xmm2,%xmm2
 4ea5895:	vextracti64x4 $0x1,%zmm0,%ymm3
 4ea589c:	movzwl 0xd0(%rsp),%eax
 4ea58a4:	mov    0x80(%rdi),%r12
 4ea58ab:	vpxor  %xmm1,%xmm1,%xmm1
 4ea58af:	vptestmd %zmm0,%zmm0,%k0
 4ea58b5:	not    %r9d
 4ea58b8:	mov    %rdx,%rbx
 4ea58bb:	kmovd  %k0,%ebp
 4ea58bf:	and    %r8d,%ebp
 4ea58c2:	and    %bp,%r9w
 4ea58c6:	vpgatherdq (%r10,%ymm0,8),%zmm2{%k1}
 4ea58cd:	kmovd  %r11d,%k1
 4ea58d2:	vpgatherdq (%r10,%ymm3,8),%zmm1{%k1}
 4ea58d9:	je     4ea59da <executable_resolve_mixed+0x16a>
 4ea58df:	mov    %ebp,%r15d
 4ea58e2:	mov    0x6c(%rdi),%ebp
 4ea58e5:	mov    0x20(%rdi),%r11
 4ea58e9:	mov    $0x4,%r14d
 4ea58ef:	vpaddd -0x4329ded(%rip){1to16},%zmm0,%zmm5        # b7bb0c <link_program_emit_worker.forms+0x6c>
 4ea58f9:	vpxor  %xmm8,%xmm8,%xmm8
 4ea58fe:	vpxor  %xmm7,%xmm7,%xmm7
 4ea5902:	cmp    $0x4,%ebp
 4ea5905:	cmovb  %ebp,%r14d
 4ea5909:	mov    $0xf,%ebp
 4ea590e:	bzhi   %r14d,%ebp,%ebp
 4ea5913:	kmovd  %ebp,%k1
 4ea5917:	vpmovzxdq %ymm5,%zmm6
 4ea591d:	vextracti64x4 $0x1,%zmm5,%ymm5
 4ea5924:	vmovdqu8 (%r11),%xmm4{%k1}{z}
 4ea592a:	kmovd  %r9d,%k1
 4ea592f:	vpcmpltud -0x4329e32(%rip){1to16},%zmm0,%k2{%k1}        # b7bb08 <link_program_emit_worker.forms+0x68>
 4ea593a:	vpmovzxdq %ymm5,%zmm5
 4ea5940:	knotw  %k2,%k0
 4ea5944:	vpbroadcastd %xmm4,%zmm4
 4ea594a:	kmovd  %k0,%ebp
 4ea594e:	and    %r9d,%ebp
 4ea5951:	shr    $0x8,%r9d
 4ea5955:	mov    %ebp,%r14d
 4ea5958:	kmovd  %ebp,%k4
 4ea595c:	shr    $0x8,%r14d
 4ea5960:	kmovd  %ebp,%k3
 4ea5964:	mov    %r15d,%ebp
 4ea5967:	vpgatherqd (%r11,%zmm6,1),%ymm8{%k4}
 4ea596e:	kmovd  %r14d,%k4
 4ea5973:	vpgatherqd (%r11,%zmm5,1),%ymm7{%k4}
 4ea597a:	vpmovzxdq %ymm0,%zmm5
 4ea5980:	vpslld $0x3,%zmm0,%zmm0
 4ea5987:	vpsrlvd %zmm0,%zmm4,%zmm0
 4ea598d:	vinserti64x4 $0x1,%ymm7,%zmm8,%zmm6
 4ea5994:	vpsrld $0x18,%zmm6,%zmm4{%k3}{z}
 4ea599b:	vpandd -0x4329e8d(%rip){1to16},%zmm0,%zmm4{%k2}        # b7bb18 <link_program_emit_worker.forms+0x78>
 4ea59a5:	vpaddd -0x4329e9f(%rip){1to16},%zmm4,%zmm0        # b7bb10 <link_program_emit_worker.forms+0x70>
 4ea59af:	vpcmpltud -0x4329ea6(%rip){1to16},%zmm0,%k0{%k1}        # b7bb14 <link_program_emit_worker.forms+0x74>
 4ea59ba:	vpmovzxdq %ymm3,%zmm0
 4ea59c0:	vpgatherqq (%r10,%zmm5,8),%zmm2{%k1}
 4ea59c7:	kmovd  %r9d,%k1
 4ea59cc:	vpgatherqq (%r10,%zmm0,8),%zmm1{%k1}
 4ea59d3:	kmovd  %k0,%r9d
 4ea59d7:	or     %r9d,%eax
 4ea59da:	movzwl %r8w,%r9d
 4ea59de:	mov    %ecx,%edx
 4ea59e0:	movzwl %ax,%r15d
 4ea59e4:	mov    0x990(%rbx),%eax
 4ea59ea:	mov    $0x0,%r11d
 4ea59f0:	kmovd  %r9d,%k1
 4ea59f5:	mov    %r9d,%r8d
 4ea59f8:	shr    $0x8,%r8d
 4ea59fc:	add    0x3f0(%rbx),%eax
 4ea5a02:	cmpb   $0x1,(%rbx)
 4ea5a05:	vmovdqu64 (%r12,%rdx,8),%zmm0{%k1}{z}
 4ea5a0c:	kmovd  %r8d,%k1
 4ea5a11:	vpaddq %zmm2,%zmm0,%zmm5
 4ea5a17:	vmovdqu64 0x40(%r12,%rdx,8),%zmm0{%k1}{z}
 4ea5a1f:	kmovd  %r15d,%k1
 4ea5a24:	vpmovqd %zmm5,%ymm2
 4ea5a2a:	vpaddq %zmm1,%zmm0,%zmm1
 4ea5a30:	vpmovqd %zmm1,%ymm3
 4ea5a36:	vinserti64x4 $0x1,%ymm3,%zmm2,%zmm0
 4ea5a3d:	vpbroadcastd %eax,%zmm2
 4ea5a43:	jne    4ea5aa4 <executable_resolve_mixed+0x234>
 4ea5a45:	mov    0x48(%rsi),%rax
 4ea5a49:	mov    0x318(%rsi),%r10
 4ea5a50:	mov    %edx,%r8d
 4ea5a53:	mov    %r9d,%r14d
 4ea5a56:	mov    %ecx,%r9d
 4ea5a59:	shr    $0x6,%r8d
 4ea5a5d:	and    $0x3f,%r9d
 4ea5a61:	cmp    %r10,%r8
 4ea5a64:	jae    4ea5a74 <executable_resolve_mixed+0x204>
 4ea5a66:	shrx   %rdx,(%rax,%r8,8),%r11
 4ea5a6c:	cmp    $0x31,%r9d
 4ea5a70:	jae    4ea5a7d <executable_resolve_mixed+0x20d>
 4ea5a72:	jmp    4ea5a9e <executable_resolve_mixed+0x22e>
 4ea5a74:	xor    %r11d,%r11d
 4ea5a77:	cmp    $0x31,%r9d
 4ea5a7b:	jb     4ea5a9e <executable_resolve_mixed+0x22e>
 4ea5a7d:	lea    0x1(%r8),%r12
 4ea5a81:	mov    %r11,%r13
 4ea5a84:	cmp    %r10,%r12
 4ea5a87:	jae    4ea5a9b <executable_resolve_mixed+0x22b>
 4ea5a89:	neg    %r9b
 4ea5a8c:	mov    %r13,%r11
 4ea5a8f:	shlx   %r9,0x8(%rax,%r8,8),%rax
 4ea5a96:	or     %rax,%r11
 4ea5a99:	jmp    4ea5a9e <executable_resolve_mixed+0x22e>
 4ea5a9b:	mov    %r13,%r11
 4ea5a9e:	and    %r14d,%r11d
 4ea5aa1:	mov    %r14d,%r9d
 4ea5aa4:	mov    0x18(%rsi),%eax
 4ea5aa7:	mov    $0x1,%r8d
 4ea5aad:	mov    0xa0(%rdi),%r13
 4ea5ab4:	mov    0xb8(%rdi),%r14
 4ea5abb:	mov    %r9d,0x4(%rsp)
 4ea5ac0:	vpsubd %zmm2,%zmm0,%zmm0{%k1}
 4ea5ac6:	mov    %r11,0x20(%rsp)
 4ea5acb:	mov    %r15d,0x10(%rsp)
 4ea5ad0:	mov    %rdx,0x28(%rsp)
 4ea5ad5:	sub    %rdx,%rax
 4ea5ad8:	cmp    $0x10,%rax
 4ea5adc:	shlx   %eax,%r8d,%eax
 4ea5ae1:	mov    $0x0,%r8d
 4ea5ae7:	cmovae %r8d,%eax
 4ea5aeb:	andn   %r9d,%ebp,%r12d
 4ea5af0:	mov    %rdi,%r9
 4ea5af3:	mov    0x8(%rbx),%rdi
 4ea5af7:	andn   %r15d,%eax,%r8d
 4ea5afc:	mov    %r8d,0x14(%rsp)
 4ea5b01:	mov    %eax,%r8d
 4ea5b04:	and    %r15d,%r8d
 4ea5b07:	mov    %r8d,%r10d
 4ea5b0a:	or     %r12d,%r10d
 4ea5b0d:	je     4ea5cd6 <executable_resolve_mixed+0x466>
 4ea5b13:	mov    0x98(%r9),%r10
 4ea5b1a:	kmovd  %r12d,%k1
 4ea5b1f:	mov    %rdx,%r11
 4ea5b22:	vpbroadcastb -0x4330e6b(%rip),%xmm4        # b74cc0 <link_program_run_model.digits+0xb80>
 4ea5b2b:	mov    0x90(%r9),%rdx
 4ea5b32:	mov    %ebp,0x8(%rsp)
 4ea5b36:	mov    %r9,0x18(%rsp)
 4ea5b3b:	vmovdqu8 (%r10,%r11,1),%xmm2{%k1}{z}
 4ea5b42:	vmovdqu8 (%rdx,%r11,1),%xmm3{%k1}{z}
 4ea5b49:	vpcmpeqb -0x4329e33(%rip),%xmm2,%k0{%k1}        # b7bd20 <executable_lay_out.first_sections+0xfc>
 4ea5b53:	kmovw  %k0,%r11d
 4ea5b57:	vpcmpeqb %xmm4,%xmm2,%k0
 4ea5b5d:	andn   %r12d,%r11d,%edx
 4ea5b62:	and    0x20(%rsp),%edx
 4ea5b66:	kmovw  %k0,%ebp
 4ea5b6a:	vptestnmb %xmm2,%xmm2,%k0
 4ea5b70:	vpandd -0x432a05e(%rip){1to4},%xmm3,%xmm2        # b7bb1c <link_program_emit_worker.forms+0x7c>
 4ea5b7a:	kmovw  %k0,%r15d
 4ea5b7e:	vpcmpeqb -0x4329e48(%rip),%xmm2,%k0        # b7bd40 <executable_lay_out.first_sections+0x11c>
 4ea5b88:	vpandd -0x432a072(%rip){1to4},%xmm3,%xmm2        # b7bb20 <link_program_emit_worker.forms+0x80>
 4ea5b92:	mov    %edx,0x4c(%rsp)
 4ea5b96:	xor    %r12d,%edx
 4ea5b99:	andn   %edx,%eax,%eax
 4ea5b9e:	mov    %eax,%r9d
 4ea5ba1:	and    %r11d,%r9d
 4ea5ba4:	and    %eax,%ebp
 4ea5ba6:	and    %eax,%r15d
 4ea5ba9:	andn   %r12d,%r9d,%r12d
 4ea5bae:	mov    %ebp,%edx
 4ea5bb0:	xor    %r9d,%eax
 4ea5bb3:	or     %r15d,%edx
 4ea5bb6:	mov    %r15d,0x50(%rsp)
 4ea5bbb:	mov    %r9d,0x48(%rsp)
 4ea5bc0:	or     %r8d,%r12d
 4ea5bc3:	kmovw  %k0,%r10d
 4ea5bc7:	vpcmpeqb %xmm4,%xmm2,%k0{%k1}
 4ea5bcd:	vpbroadcastd %edi,%zmm2
 4ea5bd3:	andn   %eax,%edx,%eax
 4ea5bd8:	not    %r12d
 4ea5bdb:	kmovw  %k0,%r8d
 4ea5bdf:	and    %r10d,%r15d
 4ea5be2:	mov    %r10d,0x44(%rsp)
 4ea5be7:	kmovd  %r12d,%k1
 4ea5bec:	mov    %r8d,0x30(%rsp)
 4ea5bf1:	mov    %rdi,%r12
 4ea5bf4:	vmovdqa32 %zmm0,%zmm0{%k1}{z}
 4ea5bfa:	kmovd  %r9d,%k1
 4ea5bff:	vpsubd %zmm2,%zmm0,%zmm0{%k1}
 4ea5c05:	test   %r9d,%r9d
 4ea5c08:	je     4ea5c5c <executable_resolve_mixed+0x3ec>
 4ea5c0a:	vpbroadcastq -0x432a86c(%rip),%zmm4        # b7b3a8 <import_section_pattern_masks+0x1e8>
 4ea5c14:	lea    -0x80000000(%r12),%rdx
 4ea5c1c:	kmovd  %r9d,%k0
 4ea5c21:	shr    $0x8,%r9d
 4ea5c25:	vpbroadcastq %rdx,%zmm2
 4ea5c2b:	kmovd  %r9d,%k1
 4ea5c30:	vpsubq %zmm2,%zmm1,%zmm1
 4ea5c36:	vpsubq %zmm2,%zmm5,%zmm3
 4ea5c3c:	kunpckbw %k0,%k1,%k0
 4ea5c40:	vpcmpnleuq %zmm4,%zmm3,%k2
 4ea5c47:	vpcmpnleuq %zmm4,%zmm1,%k3
 4ea5c4e:	kunpckbw %k2,%k3,%k2
 4ea5c52:	kandw  %k0,%k2,%k0
 4ea5c56:	kmovw  %k0,%edx
 4ea5c5a:	or     %edx,%eax
 4ea5c5c:	mov    0x30(%rsp),%edx
 4ea5c60:	mov    0x4(%rsp),%r9d
 4ea5c65:	mov    0x18(%rsp),%rdi
 4ea5c6a:	mov    %r12d,%r8d
 4ea5c6d:	neg    %r8d
 4ea5c70:	mov    %eax,0x34(%rsp)
 4ea5c74:	andn   %r15d,%edx,%edx
 4ea5c79:	kmovd  %edx,%k1
 4ea5c7d:	vpbroadcastd %r8d,%zmm0{%k1}
 4ea5c83:	test   %ebp,%ebp
 4ea5c85:	jne    4ea5f92 <executable_resolve_mixed+0x722>
 4ea5c8b:	mov    0x20(%rsp),%r8
 4ea5c90:	mov    0x44(%rsp),%edx
 4ea5c94:	mov    %eax,%edi
 4ea5c96:	andn   0x50(%rsp),%edx,%edx
 4ea5c9d:	or     %edx,%edi
 4ea5c9f:	jne    4ea5fd4 <executable_resolve_mixed+0x764>
 4ea5ca5:	mov    0x8(%rsp),%eax
 4ea5ca9:	mov    0x30(%rsp),%edx
 4ea5cad:	or     %edx,0x10(%rsp)
 4ea5cb1:	or     %r11d,%eax
 4ea5cb4:	xor    %edx,%edx
 4ea5cb6:	cmpb   $0x0,0x1(%rbx)
 4ea5cba:	cmove  %r11d,%edx
 4ea5cbe:	or     0x14(%rsp),%ebp
 4ea5cc2:	xor    0x4c(%rsp),%r9d
 4ea5cc7:	or     0x48(%rsp),%ebp
 4ea5ccb:	or     %r15d,%ebp
 4ea5cce:	mov    %ebp,0x14(%rsp)
 4ea5cd2:	mov    %eax,%ebp
 4ea5cd4:	jmp    4ea5ce5 <executable_resolve_mixed+0x475>
 4ea5cd6:	mov    0x4(%rsp),%r9d
 4ea5cdb:	mov    0x20(%rsp),%r8
 4ea5ce0:	mov    %rdi,%r12
 4ea5ce3:	xor    %edx,%edx
 4ea5ce5:	and    %r8d,%ebp
 4ea5ce8:	mov    %r9d,0x4(%rsp)
 4ea5ced:	mov    %ebp,%eax
 4ea5cef:	or     0xd8(%rsp),%eax
 4ea5cf6:	je     4ea5d63 <executable_resolve_mixed+0x4f3>
 4ea5cf8:	mov    0x28(%rsp),%rdi
 4ea5cfd:	mov    0x98(%rsi),%r8
 4ea5d04:	mov    0x318(%rsi),%r11
 4ea5d0b:	mov    0x10(%rsp),%r15d
 4ea5d10:	mov    %ecx,%r10d
 4ea5d13:	and    $0x3f,%r10d
 4ea5d17:	mov    %edi,%r9d
 4ea5d1a:	shr    $0x6,%r9d
 4ea5d1e:	cmp    %r11,%r9
 4ea5d21:	jae    4ea5e76 <executable_resolve_mixed+0x606>
 4ea5d27:	shrx   %rdi,(%r8,%r9,8),%rdi
 4ea5d2d:	cmp    $0x31,%r10d
 4ea5d31:	jae    4ea5e82 <executable_resolve_mixed+0x612>
 4ea5d37:	mov    0x4(%rsp),%r9d
 4ea5d3c:	and    %edi,%eax
 4ea5d3e:	je     4ea5ead <executable_resolve_mixed+0x63d>
 4ea5d44:	mov    0x14(%rsp),%edi
 4ea5d48:	andn   %eax,%edi,%edi
 4ea5d4d:	kmovd  %edi,%k1
 4ea5d51:	mov    0x28(%rsp),%rdi
 4ea5d56:	vmovdqu32 (%r14,%rdi,4),%zmm0{%k1}
 4ea5d5d:	test   %edx,%edx
 4ea5d5f:	jne    4ea5d6e <executable_resolve_mixed+0x4fe>
 4ea5d61:	jmp    4ea5d94 <executable_resolve_mixed+0x524>
 4ea5d63:	mov    0x10(%rsp),%r15d
 4ea5d68:	xor    %eax,%eax
 4ea5d6a:	test   %edx,%edx
 4ea5d6c:	je     4ea5d94 <executable_resolve_mixed+0x524>
 4ea5d6e:	mov    0xe0(%rsp),%rdi
 4ea5d76:	kmovd  %edx,%k1
 4ea5d7a:	vpminsd (%rdi),%zmm0,%zmm1
 4ea5d80:	vmovdqa32 %zmm1,(%rdi){%k1}
 4ea5d86:	vpmaxsd 0x40(%rdi),%zmm0,%zmm1
 4ea5d8d:	vmovdqa32 %zmm1,0x40(%rdi){%k1}
 4ea5d94:	mov    0x28(%rsp),%rdx
 4ea5d99:	kmovd  %r9d,%k1
 4ea5d9e:	vmovdqu32 %zmm0,(%r14,%rdx,4){%k1}
 4ea5da5:	test   %eax,%eax
 4ea5da7:	je     4ea5e38 <executable_resolve_mixed+0x5c8>
 4ea5dad:	mov    %eax,%edx
 4ea5daf:	jmp    4ea5e00 <executable_resolve_mixed+0x590>
 4ea5db1:	data16 data16 data16 data16 data16 cs nopw 0x0(%rax,%rax,1)
 4ea5dc0:	mov    0x0(%r13,%r8,4),%r9d
 4ea5dc5:	mov    %rdi,%r8
 4ea5dc8:	sub    0x3d0(%rbx),%r8
 4ea5dcf:	mov    0x4b0(%rbx),%r11d
 4ea5dd6:	mov    0x1e0(%rsi),%r10
 4ea5ddd:	sub    %edi,%r11d
 4ea5de0:	blsr   %edx,%edx
 4ea5de5:	movw   $0x25ff,(%r10,%r8,1)
 4ea5dec:	lea    -0x6(%r11,%r9,8),%edi
 4ea5df1:	mov    %edi,0x2(%r10,%r8,1)
 4ea5df6:	movw   $0x9066,0x6(%r10,%r8,1)
 4ea5dfe:	je     4ea5e38 <executable_resolve_mixed+0x5c8>
 4ea5e00:	xor    %r9d,%r9d
 4ea5e03:	tzcnt  %edx,%r9d
 4ea5e08:	mov    0xd8(%rsp),%r10d
 4ea5e10:	lea    (%r9,%rcx,1),%r8d
 4ea5e14:	mov    (%r14,%r8,4),%edi
 4ea5e18:	bt     %r9d,%r10d
 4ea5e1c:	jae    4ea5dc0 <executable_resolve_mixed+0x550>
 4ea5e1e:	mov    %rdi,%r8
 4ea5e21:	sub    0x3d0(%rbx),%r8
 4ea5e28:	mov    %r8,%r9
 4ea5e2b:	shr    $0x3,%r9
 4ea5e2f:	add    0x1ce0(%rbx),%r9d
 4ea5e36:	jmp    4ea5dcf <executable_resolve_mixed+0x55f>
 4ea5e38:	test   %eax,0xd8(%rsp)
 4ea5e3f:	je     4ea5edf <executable_resolve_mixed+0x66f>
 4ea5e45:	mov    0x28(%rsp),%rdi
 4ea5e4a:	mov    0x70(%rsi),%rdx
 4ea5e4e:	mov    0x318(%rsi),%r10
 4ea5e55:	mov    %ecx,%r9d
 4ea5e58:	and    $0x3f,%r9d
 4ea5e5c:	mov    %edi,%r8d
 4ea5e5f:	shr    $0x6,%r8d
 4ea5e63:	cmp    %r10,%r8
 4ea5e66:	jae    4ea5ebc <executable_resolve_mixed+0x64c>
 4ea5e68:	shrx   %rdi,(%rdx,%r8,8),%rdi
 4ea5e6e:	cmp    $0x31,%r9d
 4ea5e72:	jae    4ea5ec4 <executable_resolve_mixed+0x654>
 4ea5e74:	jmp    4ea5eda <executable_resolve_mixed+0x66a>
 4ea5e76:	xor    %edi,%edi
 4ea5e78:	cmp    $0x31,%r10d
 4ea5e7c:	jb     4ea5d37 <executable_resolve_mixed+0x4c7>
 4ea5e82:	mov    %ebp,0x8(%rsp)
 4ea5e86:	lea    0x1(%r9),%rbp
 4ea5e8a:	cmp    %r11,%rbp
 4ea5e8d:	jae    4ea5e9c <executable_resolve_mixed+0x62c>
 4ea5e8f:	neg    %r10b
 4ea5e92:	shlx   %r10,0x8(%r8,%r9,8),%r8
 4ea5e99:	or     %r8,%rdi
 4ea5e9c:	mov    0x8(%rsp),%ebp
 4ea5ea0:	mov    0x4(%rsp),%r9d
 4ea5ea5:	and    %edi,%eax
 4ea5ea7:	jne    4ea5d44 <executable_resolve_mixed+0x4d4>
 4ea5ead:	xor    %eax,%eax
 4ea5eaf:	test   %edx,%edx
 4ea5eb1:	jne    4ea5d6e <executable_resolve_mixed+0x4fe>
 4ea5eb7:	jmp    4ea5d94 <executable_resolve_mixed+0x524>
 4ea5ebc:	xor    %edi,%edi
 4ea5ebe:	cmp    $0x31,%r9d
 4ea5ec2:	jb     4ea5eda <executable_resolve_mixed+0x66a>
 4ea5ec4:	lea    0x1(%r8),%r11
 4ea5ec8:	cmp    %r10,%r11
 4ea5ecb:	jae    4ea5eda <executable_resolve_mixed+0x66a>
 4ea5ecd:	neg    %r9b
 4ea5ed0:	shlx   %r9,0x8(%rdx,%r8,8),%rdx
 4ea5ed7:	or     %rdx,%rdi
 4ea5eda:	andn   %eax,%edi,%eax
 4ea5edf:	andn   0xd8(%rsp),%eax,%eax
 4ea5ee9:	mov    0x4(%rsp),%edx
 4ea5eed:	not    %eax
 4ea5eef:	andn   %eax,%ebp,%eax
 4ea5ef4:	and    %edx,%eax
 4ea5ef6:	cmpb   $0x2,0x13(%rsi)
 4ea5efa:	kmovd  %eax,%k1
 4ea5efe:	mov    0x28(%rsp),%rax
 4ea5f03:	vmovdqu32 0x0(%r13,%rax,4),%zmm0{%k1}{z}
 4ea5f0b:	vptestmd %zmm0,%zmm0,%k0{%k1}
 4ea5f11:	kmovw  %k0,%eax
 4ea5f15:	jne    4ea5f24 <executable_resolve_mixed+0x6b4>
 4ea5f17:	mov    0x990(%rbx),%rdx
 4ea5f1e:	test   %eax,%eax
 4ea5f20:	jne    4ea5f75 <executable_resolve_mixed+0x705>
 4ea5f22:	jmp    4ea5f2a <executable_resolve_mixed+0x6ba>
 4ea5f24:	xor    %edx,%edx
 4ea5f26:	test   %eax,%eax
 4ea5f28:	jne    4ea5f75 <executable_resolve_mixed+0x705>
 4ea5f2a:	add    $0x98,%rsp
 4ea5f31:	pop    %rbx
 4ea5f32:	pop    %r12
 4ea5f34:	pop    %r13
 4ea5f36:	pop    %r14
 4ea5f38:	pop    %r15
 4ea5f3a:	pop    %rbp
 4ea5f3b:	vzeroupper
 4ea5f3e:	ret
 4ea5f3f:	nop
 4ea5f40:	mov    (%r9,%rdi,8),%r9
 4ea5f44:	movslq (%r14,%rdi,4),%r10
 4ea5f48:	mov    0x0(%r13,%rdi,4),%edi
 4ea5f4d:	lea    (%rdx,%r10,1),%r11
 4ea5f51:	add    %r12,%r10
 4ea5f54:	test   %r9,%r9
 4ea5f57:	cmovne %r9,%r10
 4ea5f5b:	mov    0x340(%rsi),%r9
 4ea5f62:	bt     %r8d,%r15d
 4ea5f66:	cmovb  %r11,%r10
 4ea5f6a:	blsr   %eax,%eax
 4ea5f6f:	mov    %r10,(%r9,%rdi,8)
 4ea5f73:	je     4ea5f2a <executable_resolve_mixed+0x6ba>
 4ea5f75:	mov    0x348(%rsi),%r9
 4ea5f7c:	xor    %r8d,%r8d
 4ea5f7f:	tzcnt  %eax,%r8d
 4ea5f84:	lea    (%r8,%rcx,1),%edi
 4ea5f88:	test   %r9,%r9
 4ea5f8b:	jne    4ea5f40 <executable_resolve_mixed+0x6d0>
 4ea5f8d:	xor    %r9d,%r9d
 4ea5f90:	jmp    4ea5f44 <executable_resolve_mixed+0x6d4>
 4ea5f92:	lea    0x34(%rsp),%r8
 4ea5f97:	mov    %rsi,0x18(%rsp)
 4ea5f9c:	mov    %rbx,%rsi
 4ea5f9f:	mov    %ecx,%edx
 4ea5fa1:	mov    %rcx,0x38(%rsp)
 4ea5fa6:	mov    %ebp,%ecx
 4ea5fa8:	mov    %r11d,0xc(%rsp)
 4ea5fad:	call   4ea602b <executable_resolve_named>
 4ea5fb2:	mov    0xc(%rsp),%r11d
 4ea5fb7:	mov    0x20(%rsp),%r8
 4ea5fbc:	mov    0x4(%rsp),%r9d
 4ea5fc1:	mov    0x18(%rsp),%rsi
 4ea5fc6:	mov    0x38(%rsp),%rcx
 4ea5fcb:	mov    0x34(%rsp),%eax
 4ea5fcf:	jmp    4ea5c90 <executable_resolve_mixed+0x420>
 4ea5fd4:	mov    0xe8(%rsp),%rdi
 4ea5fdc:	mov    %rsi,0x18(%rsp)
 4ea5fe1:	mov    %ecx,%esi
 4ea5fe3:	mov    %rcx,0x38(%rsp)
 4ea5fe8:	mov    %eax,%ecx
 4ea5fea:	vmovdqu64 %zmm0,0x50(%rsp)
 4ea5ff5:	mov    %r11d,0xc(%rsp)
 4ea5ffa:	vzeroupper
 4ea5ffd:	call   4ea60c3 <executable_resolve_refuse>
 4ea6002:	vmovdqu64 0x50(%rsp),%zmm0
 4ea600d:	mov    0xc(%rsp),%r11d
 4ea6012:	mov    0x20(%rsp),%r8
 4ea6017:	mov    0x4(%rsp),%r9d
 4ea601c:	mov    0x18(%rsp),%rsi
 4ea6021:	mov    0x38(%rsp),%rcx
 4ea6026:	jmp    4ea5ca5 <executable_resolve_mixed+0x435>

0000000004ea602b <executable_resolve_named>:
 4ea602b:	push   %rbp
 4ea602c:	push   %r15
 4ea602e:	push   %r14
 4ea6030:	push   %r13
 4ea6032:	push   %r12
 4ea6034:	push   %rbx
 4ea6035:	sub    $0x58,%rsp
 4ea6039:	mov    %r8,0x8(%rsp)
 4ea603e:	mov    %ecx,%ebp
