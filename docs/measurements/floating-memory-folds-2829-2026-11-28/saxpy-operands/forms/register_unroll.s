.intel_syntax noprefix
.text
.globl register_unroll
.type register_unroll,@function
register_unroll:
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
 jmp .L19c4
.L187c:
 xor eax,eax
.L187e:
 cmp rax,r9
.L1881:
 jb .L188d
.L1883:
 mov r8,QWORD PTR [rsp-0x8]
.L1888:
 jmp .L197a
.L188d:
 mov rdx,r9
.L1890:
 sub rdx,0x80
.L1897:
 cmp r9,0x80
.L189e:
 jbe .L1975
.L18a4:
 mov r8,QWORD PTR [rsp-0x8]
.L18a9:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4]
.L18b0:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4]
 vfmadd231ps zmm2,zmm1,zmm3
.L18b7:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.L18be:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x40]
.L18c6:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x40]
 vfmadd231ps zmm2,zmm1,zmm3
.L18ce:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x40],zmm2
.L18d6:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x80]
.L18de:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x80]
 vfmadd231ps zmm2,zmm1,zmm3
.L18e6:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x80],zmm2
.L18ee:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0xc0]
.L18f6:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0xc0]
 vfmadd231ps zmm2,zmm1,zmm3
.L18fe:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0xc0],zmm2
.L1906:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x100]
.L190e:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x100]
 vfmadd231ps zmm2,zmm1,zmm3
.L1916:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x100],zmm2
.L191e:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x140]
.L1926:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x140]
 vfmadd231ps zmm2,zmm1,zmm3
.L192e:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x140],zmm2
.L1936:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x180]
.L193e:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x180]
 vfmadd231ps zmm2,zmm1,zmm3
.L1946:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x180],zmm2
.L194e:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4+0x1c0]
.L1956:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4+0x1c0]
 vfmadd231ps zmm2,zmm1,zmm3
.L195e:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4+0x1c0],zmm2
.L1966:
 add rax,0x80
.L196c:
 cmp rax,rdx
.L196f:
 jb .L18a9
.L1975:
 mov r8,QWORD PTR [rsp-0x8]
.L197a:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4]
.L1981:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4]
 vfmadd231ps zmm2,zmm1,zmm3
.L1988:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.L198f:
 add rax,0x10
.L1993:
 cmp rax,r9
.L1996:
 jb .L197a
.L1998:
 mov rdi,QWORD PTR [rsp-0x20]
.L199d:
 mov rsi,QWORD PTR [rsp-0x18]
.L19a2:
 mov rdx,QWORD PTR [rsp-0x10]
.L19a7:
 jmp .L19c4
.L19a9:
 vmovss xmm1,DWORD PTR [rdi+r9*4]
.L19af:
 vfmadd231ss xmm1,xmm0,DWORD PTR [rsi+r9*4]
.L19b5:
 vmovss DWORD PTR [rdi+r9*4],xmm1
.L19bb:
 add r9,0x1
.L19bf:
 mov rdx,QWORD PTR [rsp-0x10]
.L19c4:
 cmp r9,rdx
.L19c7:
 jb .L19a9
.L19c9:
 vzeroupper
.L19cc:
 ret
.size register_unroll,.-register_unroll
.section .note.GNU-stack,"",@progbits
