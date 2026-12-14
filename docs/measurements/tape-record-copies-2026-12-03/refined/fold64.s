Compiler a86d7d8aaef9a7c14763f084865cd48491c21cd7
0000000000001bd0 <XXH3_mul128_fold64>:
    1bd0:	55                   	push   rbp
    1bd1:	48 89 e5             	mov    rbp,rsp
    1bd4:	48 81 ec 30 00 00 00 	sub    rsp,0x30
    1bdb:	48 89 7d f8          	mov    QWORD PTR [rbp-0x8],rdi
    1bdf:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
    1be3:	48 8b 7d f8          	mov    rdi,QWORD PTR [rbp-0x8]
    1be7:	48 8b 75 f0          	mov    rsi,QWORD PTR [rbp-0x10]
    1beb:	e8 40 ff ff ff       	call   1b30 <XXH_mult64to128>
    1bf0:	48 89 45 d0          	mov    QWORD PTR [rbp-0x30],rax
    1bf4:	48 89 55 d8          	mov    QWORD PTR [rbp-0x28],rdx
    1bf8:	4c 8b 5d d0          	mov    r11,QWORD PTR [rbp-0x30]
    1bfc:	4c 89 5d e0          	mov    QWORD PTR [rbp-0x20],r11
    1c00:	4c 8b 5d d8          	mov    r11,QWORD PTR [rbp-0x28]
    1c04:	4c 89 5d e8          	mov    QWORD PTR [rbp-0x18],r11
    1c08:	48 8b 45 e0          	mov    rax,QWORD PTR [rbp-0x20]
    1c0c:	48 33 45 e8          	xor    rax,QWORD PTR [rbp-0x18]
    1c10:	c9                   	leave
    1c11:	c3                   	ret
    1c12:	c9                   	leave
    1c13:	c3                   	ret
Compiler 8a073cb16dcd9fe5f9787886c7b61bf77f2539d6
0000000000001bc0 <XXH3_mul128_fold64>:
    1bc0:	55                   	push   rbp
    1bc1:	48 89 e5             	mov    rbp,rsp
    1bc4:	48 81 ec 30 00 00 00 	sub    rsp,0x30
    1bcb:	48 89 7d f8          	mov    QWORD PTR [rbp-0x8],rdi
    1bcf:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
    1bd3:	48 8b 7d f8          	mov    rdi,QWORD PTR [rbp-0x8]
    1bd7:	48 8b 75 f0          	mov    rsi,QWORD PTR [rbp-0x10]
    1bdb:	e8 50 ff ff ff       	call   1b30 <XXH_mult64to128>
    1be0:	48 89 45 d0          	mov    QWORD PTR [rbp-0x30],rax
    1be4:	48 89 55 d8          	mov    QWORD PTR [rbp-0x28],rdx
    1be8:	f3 44 0f 6f 7d d0    	movdqu xmm15,XMMWORD PTR [rbp-0x30]
    1bee:	f3 44 0f 7f 7d e0    	movdqu XMMWORD PTR [rbp-0x20],xmm15
    1bf4:	48 8b 45 e0          	mov    rax,QWORD PTR [rbp-0x20]
    1bf8:	48 33 45 e8          	xor    rax,QWORD PTR [rbp-0x18]
    1bfc:	c9                   	leave
    1bfd:	c3                   	ret
    1bfe:	c9                   	leave
    1bff:	c3                   	ret
Compiler 090dd4116889657b55fb92922af1662702d4dba8
0000000000001bd0 <XXH3_mul128_fold64>:
    1bd0:	55                   	push   rbp
    1bd1:	48 89 e5             	mov    rbp,rsp
    1bd4:	48 81 ec 30 00 00 00 	sub    rsp,0x30
    1bdb:	48 89 7d f8          	mov    QWORD PTR [rbp-0x8],rdi
    1bdf:	48 89 75 f0          	mov    QWORD PTR [rbp-0x10],rsi
    1be3:	48 8b 7d f8          	mov    rdi,QWORD PTR [rbp-0x8]
    1be7:	48 8b 75 f0          	mov    rsi,QWORD PTR [rbp-0x10]
    1beb:	e8 40 ff ff ff       	call   1b30 <XXH_mult64to128>
    1bf0:	48 89 45 d0          	mov    QWORD PTR [rbp-0x30],rax
    1bf4:	48 89 55 d8          	mov    QWORD PTR [rbp-0x28],rdx
    1bf8:	4c 8b 5d d0          	mov    r11,QWORD PTR [rbp-0x30]
    1bfc:	4c 89 5d e0          	mov    QWORD PTR [rbp-0x20],r11
    1c00:	4c 8b 5d d8          	mov    r11,QWORD PTR [rbp-0x28]
    1c04:	4c 89 5d e8          	mov    QWORD PTR [rbp-0x18],r11
    1c08:	48 8b 45 e0          	mov    rax,QWORD PTR [rbp-0x20]
    1c0c:	48 33 45 e8          	xor    rax,QWORD PTR [rbp-0x18]
    1c10:	c9                   	leave
    1c11:	c3                   	ret
    1c12:	c9                   	leave
    1c13:	c3                   	ret
