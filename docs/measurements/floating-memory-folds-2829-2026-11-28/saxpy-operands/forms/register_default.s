.intel_syntax noprefix
.text
.globl register_default
.type register_default,@function
register_default:
.La40:
 mov rcx,rdi
.La43:
 mov r8,rsi
.La46:
 xor r9d,r9d
.La49:
 test rdx,rdx
.La4c:
 cmova r9,rdx
.La50:
 and r9,0xfffffffffffffff0
.La54:
 xor r10d,r10d
.La57:
 test r9,r9
.La5a:
 setne r10b
.La5e:
 movabs rax,0x100000000000000
.La68:
 cmp r9,rax
.La6b:
 mov eax,0x0
.La70:
 setb al
.La73:
 test r10d,r10d
.La76:
 cmovne r10d,eax
.La7a:
 mov rax,rcx
.La7d:
 mov QWORD PTR [rsp-0x20],rsi
.La82:
 mov rsi,r9
.La85:
 shl rsi,0x2
.La89:
 mov QWORD PTR [rsp-0x8],r8
.La8e:
 mov QWORD PTR [rsp-0x10],rcx
.La93:
 mov rcx,r9
.La96:
 shl rcx,0x2
.La9a:
 mov QWORD PTR [rsp-0x18],rdx
.La9f:
 mov rdx,r8
.Laa2:
 sub rdx,rax
.Laa5:
 sub rax,r8
.Laa8:
 cmp rdx,rsi
.Laab:
 mov edx,0x0
.Lab0:
 setae dl
.Lab3:
 cmp rax,rcx
.Lab6:
 mov eax,0x0
.Labb:
 setae al
.Labe:
 test edx,edx
.Lac0:
 cmovne edx,eax
.Lac3:
 test r10d,r10d
.Lac6:
 cmovne r10d,edx
.Laca:
 vbroadcastss zmm1,xmm0
.Lad0:
 test r10d,r10d
.Lad3:
 jne .Lae4
.Lad5:
 mov rsi,QWORD PTR [rsp-0x20]
.Lada:
 mov rdx,QWORD PTR [rsp-0x18]
.Ladf:
 xor r9d,r9d
.Lae2:
 jmp .Lb35
.Lae4:
 mov rcx,QWORD PTR [rsp-0x10]
.Lae9:
 mov r8,QWORD PTR [rsp-0x8]
.Laee:
 xor eax,eax
.Laf0:
 vmovdqu32 zmm2,ZMMWORD PTR [rcx+rax*4]
.Laf7:
 vmovdqu32 zmm3,ZMMWORD PTR [r8+rax*4]
 vfmadd231ps zmm2,zmm1,zmm3
.Lafe:
 vmovdqu32 ZMMWORD PTR [rcx+rax*4],zmm2
.Lb05:
 add rax,0x10
.Lb09:
 cmp rax,r9
.Lb0c:
 jb .Laf0
.Lb0e:
 mov rsi,QWORD PTR [rsp-0x20]
.Lb13:
 mov rdx,QWORD PTR [rsp-0x18]
.Lb18:
 jmp .Lb35
.Lb1a:
 vmovss xmm1,DWORD PTR [rdi+r9*4]
.Lb20:
 vfmadd231ss xmm1,xmm0,DWORD PTR [rsi+r9*4]
.Lb26:
 vmovss DWORD PTR [rdi+r9*4],xmm1
.Lb2c:
 add r9,0x1
.Lb30:
 mov rdx,QWORD PTR [rsp-0x18]
.Lb35:
 cmp r9,rdx
.Lb38:
 jb .Lb1a
.Lb3a:
 vzeroupper
.Lb3d:
 ret
.size register_default,.-register_default
.section .note.GNU-stack,"",@progbits
