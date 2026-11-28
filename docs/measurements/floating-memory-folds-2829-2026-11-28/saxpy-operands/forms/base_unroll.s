.intel_syntax noprefix
.text
.globl base_unroll
.type base_unroll,@function
base_unroll:
.L17d0:
 mov rcx,rdi
.L17d3:
 mov r8,rsi
.L17d6:
 xor r9d,r9d
.L17d9:
 test rdx,rdx
.L17dc:
 cmova r9,rdx
.L17e0:
 and r9,0xfffffffffffffff0
.L17e4:
 xor r10d,r10d
.L17e7:
 test r9,r9
.L17ea:
 setne r10b
.L17ee:
 movabs rax,0x100000000000000
.L17f8:
 cmp r9,rax
.L17fb:
 mov eax,0x0
.L1800:
 setb al
.L1803:
 test r10d,r10d
.L1806:
 cmovne r10d,eax
.L180a:
 mov rax,rcx
.L180d:
 mov QWORD PTR [rsp-0x18],rsi
.L1812:
 mov rsi,r9
.L1815:
 shl rsi,0x2
.L1819:
 mov QWORD PTR [rsp-0x10],rdx
.L181e:
 mov rdx,r8
.L1821:
 mov QWORD PTR [rsp-0x20],rdi
.L1826:
 mov rdi,r9
.L1829:
 shl rdi,0x2
.L182d:
 mov QWORD PTR [rsp-0x8],r8
.L1832:
 mov r8,rdx
.L1835:
 sub r8,rax
.L1838:
 sub rax,rdx
.L183b:
 xor edx,edx
.L183d:
 cmp r8,rsi
.L1840:
 setae dl
.L1843:
 cmp rax,rdi
.L1846:
 mov eax,0x0
.L184b:
 setae al
.L184e:
 test edx,edx
.L1850:
 cmovne edx,eax
.L1853:
 test r10d,r10d
.L1856:
 cmovne r10d,edx
.L185a:
 vbroadcastss zmm1,xmm0
.L1860:
 test r10d,r10d
.L1863:
 jne .L187c
.L1865:
 mov rdi,QWORD PTR [rsp-0x20]
.L186a:
 mov rsi,QWORD PTR [rsp-0x18]
.L186f:
 mov rdx,QWORD PTR [rsp-0x10]
.L1874:
 xor r9d,r9d
.L1877:
 jmp .L1a66
.L187c:
 xor eax,eax
.L187e:
 cmp rax,r9
.L1881:
 jb .L188d
.L1883:
 mov r8,QWORD PTR [rsp-0x8]
.L1888:
 jmp .L1a0a
.L188d:
 mov rdx,r9
.L1890:
 sub rdx,0x80
.L1897:
 cmp r9,0x80
.L189e:
 jbe .L1a05
.L18a4:
 mov r8,QWORD PTR [rsp-0x8]
.L18a9:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4]
.L18b0:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4]
.L18b7:
 vmovdqa64 zmm15,zmm2
.L18bd:
 vmovdqa64 zmm2,zmm3
.L18c3:
 vfmadd213ps zmm2,zmm1,zmm15
.L18c9:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.L18d0:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x40]
.L18d8:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x40]
.L18e0:
 vmovdqa64 zmm15,zmm2
.L18e6:
 vmovdqa64 zmm2,zmm3
.L18ec:
 vfmadd213ps zmm2,zmm1,zmm15
.L18f2:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x40],zmm2
.L18fa:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x80]
.L1902:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x80]
.L190a:
 vmovdqa64 zmm15,zmm2
.L1910:
 vmovdqa64 zmm2,zmm3
.L1916:
 vfmadd213ps zmm2,zmm1,zmm15
.L191c:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x80],zmm2
.L1924:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0xc0]
.L192c:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0xc0]
.L1934:
 vmovdqa64 zmm15,zmm2
.L193a:
 vmovdqa64 zmm2,zmm3
.L1940:
 vfmadd213ps zmm2,zmm1,zmm15
.L1946:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0xc0],zmm2
.L194e:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x100]
.L1956:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x100]
.L195e:
 vmovdqa64 zmm15,zmm2
.L1964:
 vmovdqa64 zmm2,zmm3
.L196a:
 vfmadd213ps zmm2,zmm1,zmm15
.L1970:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x100],zmm2
.L1978:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x140]
.L1980:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x140]
.L1988:
 vmovdqa64 zmm15,zmm2
.L198e:
 vmovdqa64 zmm2,zmm3
.L1994:
 vfmadd213ps zmm2,zmm1,zmm15
.L199a:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x140],zmm2
.L19a2:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x180]
.L19aa:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x180]
.L19b2:
 vmovdqa64 zmm15,zmm2
.L19b8:
 vmovdqa64 zmm2,zmm3
.L19be:
 vfmadd213ps zmm2,zmm1,zmm15
.L19c4:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x180],zmm2
.L19cc:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x1c0]
.L19d4:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x1c0]
.L19dc:
 vmovdqa64 zmm15,zmm2
.L19e2:
 vmovdqa64 zmm2,zmm3
.L19e8:
 vfmadd213ps zmm2,zmm1,zmm15
.L19ee:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x1c0],zmm2
.L19f6:
 add rax,0x80
.L19fc:
 cmp rax,rdx
.L19ff:
 jb .L18a9
.L1a05:
 mov r8,QWORD PTR [rsp-0x8]
.L1a0a:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4]
.L1a11:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4]
.L1a18:
 vmovdqa64 zmm15,zmm2
.L1a1e:
 vmovdqa64 zmm2,zmm3
.L1a24:
 vfmadd213ps zmm2,zmm1,zmm15
.L1a2a:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.L1a31:
 add rax,0x10
.L1a35:
 cmp rax,r9
.L1a38:
 jb .L1a0a
.L1a3a:
 mov rdi,QWORD PTR [rsp-0x20]
.L1a3f:
 mov rsi,QWORD PTR [rsp-0x18]
.L1a44:
 mov rdx,QWORD PTR [rsp-0x10]
.L1a49:
 jmp .L1a66
.L1a4b:
 vmovss xmm1,DWORD PTR [rdi+r9*4]
.L1a51:
 vfmadd231ss xmm1,xmm0,DWORD PTR [rsi+r9*4]
.L1a57:
 vmovss DWORD PTR [rdi+r9*4],xmm1
.L1a5d:
 add r9,0x1
.L1a61:
 mov rdx,QWORD PTR [rsp-0x10]
.L1a66:
 cmp r9,rdx
.L1a69:
 jb .L1a4b
.L1a6b:
 vzeroupper
.L1a6e:
 ret
.size base_unroll,.-base_unroll
.section .note.GNU-stack,"",@progbits
