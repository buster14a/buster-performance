
/tmp/buster-3479-distance/hybrid-znver5.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000780 <k_add_i32>:
     780:	push   rbx
     781:	push   rbp
     782:	push   r12
     784:	push   r13
     786:	push   r14
     788:	push   r15
     78a:	xor    eax,eax
     78c:	cmp    rcx,0x10
     790:	jae    79d <k_add_i32+0x1d>
     792:	mov    r8,rax
     795:	mov    rax,rcx
     798:	jmp    903 <k_add_i32+0x183>
     79d:	mov    r8,rdi
     7a0:	mov    r9,rsi
     7a3:	mov    r10,rdx
     7a6:	mov    rbx,rcx
     7a9:	and    rbx,0xfffffffffffffff0
     7ad:	mov    ebp,0x1
     7b2:	movabs r12,0x100000000000000
     7bc:	cmp    rcx,r12
     7bf:	mov    r12d,0x0
     7c5:	setb   r12b
     7c9:	test   ebp,ebp
     7cb:	cmovne ebp,r12d
     7cf:	mov    r12,r8
     7d2:	mov    r13,r12
     7d5:	mov    r14,rcx
     7d8:	shl    r14,0x2
     7dc:	mov    r15,r9
     7df:	mov    rax,rcx
     7e2:	shl    rax,0x2
     7e6:	mov    QWORD PTR [rsp-0x8],rdx
     7eb:	mov    rdx,r15
     7ee:	sub    rdx,r13
     7f1:	sub    r13,r15
     7f4:	cmp    rdx,r14
     7f7:	mov    edx,0x0
     7fc:	setae  dl
     7ff:	cmp    r13,rax
     802:	mov    eax,0x0
     807:	setae  al
     80a:	test   edx,edx
     80c:	cmovne edx,eax
     80f:	test   ebp,ebp
     811:	mov    eax,ebp
     813:	cmovne eax,edx
     816:	mov    rdx,r12
     819:	mov    rbp,rcx
     81c:	shl    rbp,0x2
     820:	mov    r12,r10
     823:	mov    r13,rcx
     826:	shl    r13,0x2
     82a:	mov    r14,r12
     82d:	sub    r14,rdx
     830:	sub    rdx,r12
     833:	cmp    r14,rbp
     836:	mov    ebp,0x0
     83b:	setae  bpl
     83f:	cmp    rdx,r13
     842:	mov    edx,0x0
     847:	setae  dl
     84a:	test   ebp,ebp
     84c:	cmove  edx,ebp
     84f:	test   eax,eax
     851:	cmovne eax,edx
     854:	test   eax,eax
     856:	jne    868 <k_add_i32+0xe8>
     858:	mov    rdx,QWORD PTR [rsp-0x8]
     85d:	mov    rax,rcx
     860:	xor    r8d,r8d
     863:	jmp    903 <k_add_i32+0x183>
     868:	mov    rax,rcx
     86b:	mov    rdx,rbx
     86e:	xor    ecx,ecx
     870:	vmovdqu32 zmm0,ZMMWORD PTR [r9+rcx*4]
     877:	vmovdqu32 zmm1,ZMMWORD PTR [r10+rcx*4]
     87e:	vpaddd zmm1,zmm0,zmm1
     884:	vmovdqu32 ZMMWORD PTR [r8+rcx*4],zmm1
     88b:	add    rcx,0x10
     88f:	cmp    rcx,rdx
     892:	jb     870 <k_add_i32+0xf0>
     894:	mov    rcx,rax
     897:	and    rcx,0xf
     89b:	test   rcx,rcx
     89e:	je     8e9 <k_add_i32+0x169>
     8a0:	mov    ebx,0x1
     8a5:	mov    r11,rbx
     8a8:	shl    r11,cl
     8ab:	mov    rcx,r11
     8ae:	sub    rcx,0x1
     8b2:	movzx  ecx,cx
     8b5:	kmovw  k1,ecx
     8b9:	lea    r9,[r9+rdx*4]
     8bd:	vpxord zmm1,zmm1,zmm1
     8c3:	vmovdqa64 zmm0,zmm1
     8c9:	vmovdqu32 zmm0{k1},ZMMWORD PTR [r9]
     8cf:	lea    r10,[r10+rdx*4]
     8d3:	vmovdqu32 zmm1{k1},ZMMWORD PTR [r10]
     8d9:	vpaddd zmm1,zmm0,zmm1
     8df:	lea    r8,[r8+rdx*4]
     8e3:	vmovdqu32 ZMMWORD PTR [r8]{k1},zmm1
     8e9:	mov    rdx,QWORD PTR [rsp-0x8]
     8ee:	mov    r8,rax
     8f1:	jmp    903 <k_add_i32+0x183>
     8f3:	mov    ecx,DWORD PTR [rsi+r8*4]
     8f7:	add    ecx,DWORD PTR [rdx+r8*4]
     8fb:	mov    DWORD PTR [rdi+r8*4],ecx
     8ff:	add    r8,0x1
     903:	cmp    r8,rax
     906:	jb     8f3 <k_add_i32+0x173>
     908:	vzeroupper
     90b:	pop    r15
     90d:	pop    r14
     90f:	pop    r13
     911:	pop    r12
     913:	pop    rbp
     914:	pop    rbx
     915:	ret
