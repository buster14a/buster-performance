.intel_syntax noprefix
.text
.globl zero_first
.type zero_first,@function
zero_first:
test rdx,rdx
 jz .Lshort_done
cmp rdx,3
 ja .Le30
vxorps xmm1,xmm1,xmm1
 vcvtsi2ss xmm1,xmm1,DWORD PTR [rsi+0]
 vmulss xmm1,xmm1,xmm0
 vmovss DWORD PTR [rdi+0],xmm1
cmp edx,1
 je .Lshort_done
vxorps xmm1,xmm1,xmm1
 vcvtsi2ss xmm1,xmm1,DWORD PTR [rsi+4]
 vmulss xmm1,xmm1,xmm0
 vmovss DWORD PTR [rdi+4],xmm1
cmp edx,2
 je .Lshort_done
vxorps xmm1,xmm1,xmm1
 vcvtsi2ss xmm1,xmm1,DWORD PTR [rsi+8]
 vmulss xmm1,xmm1,xmm0
 vmovss DWORD PTR [rdi+8],xmm1
.Lshort_done:
 ret
.Le30:
 xor eax,eax
.Le32:
 cmp rdx,0x10
.Le36:
 jae .Le40
.Le38:
 mov r9,rax
.Le3b:
 jmp .Lef4
.Le40:
 mov rcx,rdi
.Le43:
 mov r8,rsi
.Le46:
 mov r9,rdx
.Le49:
 and r9,0xfffffffffffffff0
.Le4d:
 movabs r10,0x100000000000000
.Le57:
 cmp r9,r10
.Le5a:
 mov r10d,0x0
.Le60:
 setb r10b
.Le64:
 mov rax,rcx
.Le67:
 mov QWORD PTR [rsp-0x8],rcx
.Le6c:
 mov rcx,r9
.Le6f:
 shl rcx,0x2
.Le73:
 mov QWORD PTR [rsp-0x10],rsi
.Le78:
 mov rsi,r8
.Le7b:
 sub rsi,rax
.Le7e:
 lea rax,[rcx+rcx*1]
.Le82:
 neg rax
.Le85:
 sub rsi,rcx
.Le88:
 cmp rsi,rax
.Le8b:
 mov eax,0x0
.Le90:
 setbe al
.Le93:
 and r10d,eax
.Le96:
 vbroadcastss zmm1,xmm0
.Le9c:
 test r10d,r10d
.Le9f:
 jne .Leab
.Lea1:
 mov rsi,QWORD PTR [rsp-0x10]
.Lea6:
 xor r9d,r9d
.Lea9:
 jmp .Lef4
.Leab:
 mov rcx,QWORD PTR [rsp-0x8]
.Leb0:
 xor eax,eax
.Leb2:
 vmovdqu32 zmm2,ZMMWORD PTR [r8+rax*4]
.Leb9:
 vcvtdq2ps zmm2,zmm2
.Lebf:
 vmulps zmm2,zmm2,zmm1
.Lec5:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.Lecc:
 add rax,0x10
.Led0:
 cmp rax,r9
.Led3:
 jb .Leb2
.Led5:
 mov rsi,QWORD PTR [rsp-0x10]
.Leda:
 jmp .Lef4
.Ledc:
 vxorps xmm1,xmm1,xmm1
.Lee0:
 vcvtsi2ss xmm1,xmm1,DWORD PTR [rsi+r9*4]
.Lee6:
 vmulss xmm1,xmm1,xmm0
.Leea:
 vmovss DWORD PTR [rdi+r9*4],xmm1
.Lef0:
 add r9,0x1
.Lef4:
 cmp r9,rdx
.Lef7:
 jb .Ledc
.Lef9:
 vzeroupper
.Lefc:
 ret
.size zero_first,.-zero_first
.section .note.GNU-stack,"",@progbits
