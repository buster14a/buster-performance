
/tmp/buster-3479-distance/distance-znver5.o:     file format elf64-x86-64


Disassembly of section .text:

0000000000000780 <k_add_i32>:
     780:	xor    eax,eax
     782:	cmp    rcx,0x10
     786:	jae    795 <k_add_i32+0x15>
     788:	mov    QWORD PTR [rsp-0x18],rdx
     78d:	mov    rdx,rcx
     790:	jmp    8cd <k_add_i32+0x14d>
     795:	mov    r8,rdi
     798:	mov    r9,rsi
     79b:	mov    r10,rdx
     79e:	mov    rax,rcx
     7a1:	and    rax,0xfffffffffffffff0
     7a5:	mov    QWORD PTR [rsp-0x18],rdx
     7aa:	movabs rdx,0x100000000000000
     7b4:	cmp    rcx,rdx
     7b7:	mov    edx,0x0
     7bc:	setb   dl
     7bf:	mov    QWORD PTR [rsp-0x20],rsi
     7c4:	mov    rsi,r8
     7c7:	mov    QWORD PTR [rsp-0x28],rdi
     7cc:	mov    rdi,rsi
     7cf:	mov    QWORD PTR [rsp-0x10],r8
     7d4:	mov    r8,rcx
     7d7:	shl    r8,0x2
     7db:	mov    QWORD PTR [rsp-0x8],r9
     7e0:	sub    r9,rdi
     7e3:	lea    rdi,[r8+r8*1]
     7e7:	neg    rdi
     7ea:	sub    r9,r8
     7ed:	cmp    r9,rdi
     7f0:	mov    r9d,0x0
     7f6:	setbe  r9b
     7fa:	and    edx,r9d
     7fd:	mov    r9,r10
     800:	sub    r9,rsi
     803:	sub    r9,r8
     806:	xor    esi,esi
     808:	cmp    r9,rdi
     80b:	setbe  sil
     80f:	and    edx,esi
     811:	test   edx,edx
     813:	jne    829 <k_add_i32+0xa9>
     815:	mov    rdi,QWORD PTR [rsp-0x28]
     81a:	mov    rsi,QWORD PTR [rsp-0x20]
     81f:	mov    rdx,rcx
     822:	xor    eax,eax
     824:	jmp    8cd <k_add_i32+0x14d>
     829:	mov    rdx,rcx
     82c:	mov    r8,QWORD PTR [rsp-0x10]
     831:	mov    r9,QWORD PTR [rsp-0x8]
     836:	xor    esi,esi
     838:	vmovdqu32 zmm0,ZMMWORD PTR [r9+rsi*4]
     83f:	vmovdqu32 zmm1,ZMMWORD PTR [r10+rsi*4]
     846:	vpaddd zmm1,zmm0,zmm1
     84c:	vmovdqu32 ZMMWORD PTR [r8+rsi*4],zmm1
     853:	add    rsi,0x10
     857:	cmp    rsi,rax
     85a:	jb     838 <k_add_i32+0xb8>
     85c:	mov    rcx,rdx
     85f:	and    rcx,0xf
     863:	test   rcx,rcx
     866:	je     8ab <k_add_i32+0x12b>
     868:	mov    esi,0x1
     86d:	shl    rsi,cl
     870:	sub    rsi,0x1
     874:	movzx  ecx,si
     877:	kmovw  k1,ecx
     87b:	lea    r9,[r9+rax*4]
     87f:	vpxord zmm1,zmm1,zmm1
     885:	vmovdqa64 zmm0,zmm1
     88b:	vmovdqu32 zmm0{k1},ZMMWORD PTR [r9]
     891:	lea    r10,[r10+rax*4]
     895:	vmovdqu32 zmm1{k1},ZMMWORD PTR [r10]
     89b:	vpaddd zmm1,zmm0,zmm1
     8a1:	lea    r8,[r8+rax*4]
     8a5:	vmovdqu32 ZMMWORD PTR [r8]{k1},zmm1
     8ab:	mov    rdi,QWORD PTR [rsp-0x28]
     8b0:	mov    rsi,QWORD PTR [rsp-0x20]
     8b5:	mov    rax,rdx
     8b8:	jmp    8cd <k_add_i32+0x14d>
     8ba:	mov    ecx,DWORD PTR [rsi+rax*4]
     8bd:	mov    r8,QWORD PTR [rsp-0x18]
     8c2:	add    ecx,DWORD PTR [r8+rax*4]
     8c6:	mov    DWORD PTR [rdi+rax*4],ecx
     8c9:	add    rax,0x1
     8cd:	cmp    rax,rdx
     8d0:	jb     8ba <k_add_i32+0x13a>
     8d2:	vzeroupper
     8d5:	ret
