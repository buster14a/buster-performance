support 5077de emit.c:3534    cmp DWORD PTR [rdi+0x14],0x40
support 5077e2 emit.c:3534    ja 5077f7 <wf_opt_emit_func+0x137>
support 5077e4 emit.c:3534    xor r14d,r14d
support 5077e7 emit.c:3535    cmp BYTE PTR [rsi+0xac],0x0
support 5077ee emit.c:3535    mov eax,0x6b6c4c
support 5077f3 emit.c:3535    cmovne r14,rax
size 50782b emit.c:3538    mov edx,DWORD PTR [rsi+0xd0]
size 507831 emit.c:3538    test rdx,rdx
size 507834 emit.c:3490    je 507b4b <wf_opt_emit_func+0x48b>
size 50783a emit.c:3490    vmovdqa64 zmm1,ZMMWORD PTR [rip+0x18983c] # 691080 <__rseq_flags+0x10064>
size 507844 emit.c:3490    vmovdqa64 zmm2,ZMMWORD PTR [rip+0x189872] # 6910c0 <__rseq_flags+0x100a4>
size 50784e emit.c:3490    vmovdqa64 zmm3,ZMMWORD PTR [rip+0x1898a8] # 691100 <__rseq_flags+0x100e4>
size 507858 emit.c:3490    vmovdqa64 zmm4,ZMMWORD PTR [rip+0x1898de] # 691140 <__rseq_flags+0x10124>
size 507862 emit.c:3490    vpbroadcastd zmm5,DWORD PTR [rip+0x1a3220] # 6aaa8c <max.0+0x27c>
size 50786c emit.c:3490    vbroadcasti32x4 zmm6,XMMWORD PTR [rip+0x1a29fa] # 6aa270 <wf_b2_soa_ret_reg_lut+0xfd0>
size 507876 emit.c:3490    vpbroadcastd zmm7,DWORD PTR [rip+0x1a3210] # 6aaa90 <max.0+0x280>
size 507880 emit.c:3490    vpbroadcastd zmm8,DWORD PTR [rip+0x1a320a] # 6aaa94 <max.0+0x284>
size 50788a emit.c:3490    vmovdqa64 zmm9,ZMMWORD PTR [rip+0x1897ac] # 691040 <__rseq_flags+0x10024>
size 507894 emit.c:3490    mov r8,QWORD PTR [rsi+0xc0]
size 50789b emit.c:3490    mov r9d,0xffffffff
size 5078a1 emit.c:3490    mov r10d,0x100
size 5078a7 emit.c:3490    xor edi,edi
size 5078a9 emit.c:3490    xor r12d,r12d
size 5078ac emit.c:3490    xor r11d,r11d
size 5078af emit.c:3490    jmp 5078d8 <wf_opt_emit_func+0x218>
size 5078b1 emit.c:3490    data16 data16 data16 data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
size 5078c0 emit.c:3490    vpandd zmm10,zmm10,zmm5
size 5078c6 emit.c:3510    add r11d,ebx
size 5078c9 emit.c:3510    vpaddd zmm0{k1},zmm0,zmm10
size 5078cf emit.c:3490    cmp r11d,edx
size 5078d2 emit.c:3490    jae 507ae2 <wf_opt_emit_func+0x422>
size 5078d8 emit.c:3492    mov ebp,edx
size 5078da emit.c:3492    sub ebp,r11d
size 5078dd emit.c:3492    mov ebx,0x10
size 5078e2 emit.c:3494    mov r15d,r11d
size 5078e5 emit.c:3492    cmp ebp,0x10
size 5078e8 emit.c:3492    cmovb ebx,ebp
size 5078eb emit.c:3494    shl r15,0x4
size 5078ef emit.c:3494    add r15,r8
size 5078f2 b2.h:299       cmp ebp,0xf
size 5078f5 b2.h:299       jbe 507920 <wf_opt_emit_func+0x260>
size 5078f7 b2.h:301       vmovdqu64 zmm11,ZMMWORD PTR [r15]
size 5078fd b2.h:301       vmovdqu64 zmm10,ZMMWORD PTR [r15+0x80]
size 507904 b2.h:301       vmovdqu64 zmm12,ZMMWORD PTR [r15+0xc0]
size 50790b emit.c:3495    vpermt2q zmm11,zmm1,ZMMWORD PTR [r15+0x40]
size 507912 b2.h:302       jmp 5079c0 <wf_opt_emit_func+0x300>
size 507917 b2.h:302       nop WORD PTR [rax+rax*1+0x0]
size 507920 b2.h:305       lea r14d,[rbx+rbx*1]
size 507924 b2.h:305       shlx eax,r9d,r14d
size 507929 b2.h:305       not al
size 50792b b2.h:306       kmovd k1,eax
size 50792f b2.h:306       vmovdqu64 zmm11{k1}{z},ZMMWORD PTR [r15]
size 507935 b2.h:303       cmp ebp,0x4
size 507938 b2.h:303       jbe 5079a0 <wf_opt_emit_func+0x2e0>
size 50793a b2.h:305       lea eax,[r14-0x8]
size 50793e b2.h:305       vpxor xmm12,xmm12,xmm12
size 507943 b2.h:305       shlx eax,r9d,eax
size 507948 b2.h:305       not al
size 50794a b2.h:306       kmovd k1,eax
size 50794e b2.h:306       vmovdqu64 zmm10{k1}{z},ZMMWORD PTR [r15+0x40]
size 507955 emit.c:3495    vpermt2q zmm11,zmm1,zmm10
size 50795b b2.h:303       cmp ebp,0x8
size 50795e b2.h:303       jbe 5079b2 <wf_opt_emit_func+0x2f2>
size 507960 b2.h:305       lea eax,[r14-0x10]
size 507964 b2.h:305       shlx eax,r9d,eax
size 507969 b2.h:305       not al
size 50796b b2.h:306       kmovd k1,eax
size 50796f b2.h:306       vmovdqu64 zmm10{k1}{z},ZMMWORD PTR [r15+0x80]
size 507976 b2.h:303       cmp ebp,0xd
size 507979 b2.h:303       jb 5079c0 <wf_opt_emit_func+0x300>
size 50797b b2.h:305       add r14b,0xe8
size 50797f b2.h:305       shlx eax,r9d,r14d
size 507984 b2.h:305       not al
size 507986 b2.h:306       kmovd k1,eax
size 50798a b2.h:306       vmovdqu64 zmm12{k1}{z},ZMMWORD PTR [r15+0xc0]
size 507991 b2.h:306       jmp 5079c0 <wf_opt_emit_func+0x300>
size 507993 b2.h:306       data16 data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
size 5079a0 b2.h:306       vpxor xmm10,xmm10,xmm10
size 5079a5 emit.c:3495    vpermt2q zmm11,zmm9,zmm10
size 5079ab emit.c:3495    vpxor xmm12,xmm12,xmm12
size 5079b0 b2.h:303       jmp 5079c0 <wf_opt_emit_func+0x300>
size 5079b2 b2.h:303       vpxor xmm10,xmm10,xmm10
size 5079b7 b2.h:303       nop WORD PTR [rax+rax*1+0x0]
size 5079c0 emit.c:3496    vpermt2q zmm10,zmm1,zmm12
size 5079c6 emit.c:3496    shlx eax,r9d,ebx
size 5079cb emit.c:3496    not eax
size 5079cd emit.c:3500    kmovd k1,eax
size 5079d1 emit.c:3501    mov eax,r12d
size 5079d4 emit.c:3501    and eax,0x100
size 5079d9 emit.c:3498    vpermt2d zmm11,zmm2,zmm10
size 5079df emit.c:3499    vmovdqa64 zmm10,zmm3
size 5079e5 emit.c:3499    vpermt2b zmm10,zmm11,zmm4
size 5079eb emit.c:3501    vpandq zmm11,zmm11,zmm6
size 5079f1 emit.c:3501    vpcmpeqd k0,zmm11,zmm7
size 5079f7 emit.c:3501    kortestw k0,k0
size 5079fb emit.c:3501    cmovne eax,r10d
size 5079ff emit.c:3501    and r12d,0xffff00ff
size 507a06 emit.c:3501    or r12d,eax
size 507a09 emit.c:3502    vptestmd k0,zmm10,zmm8
size 507a0f emit.c:3503    ktestw k0,k1
size 507a13 emit.c:3503    je 5078c0 <wf_opt_emit_func+0x200>
size 507a19 emit.c:3502    kandw k0,k0,k1
size 507a1d emit.c:3502    kmovd eax,k0
size 507a21 emit.c:3502    movzx ebp,ax
size 507a24 emit.c:3502    jmp 507a5d <wf_opt_emit_func+0x39d>
size 507a26 emit.c:3502    cs nop WORD PTR [rax+rax*1+0x0]
size 507a30 emit.c:3477    xor r13d,r13d
size 507a33 emit.c:3477    cmp r14b,0x7b
size 507a37 emit.c:3477    sete r13b
size 507a3b emit.c:3477    shl r13d,0x4
size 507a3f emit.c:3507    cmp r13d,edi
size 507a42 emit.c:3507    cmova edi,r13d
size 507a46 emit.c:3508    xor eax,eax
size 507a48 emit.c:3508    cmp r14b,0x6e
size 507a4c emit.c:3508    sete al
size 507a4f emit.c:3508    or r12d,eax
size 507a52 emit.c:3503    blsr ebp,ebp
size 507a57 emit.c:3503    je 5078c0 <wf_opt_emit_func+0x200>
size 507a5d emit.c:3505    xor eax,eax
size 507a5f emit.c:3505    tzcnt eax,ebp
size 507a63 emit.c:3505    shl eax,0x4
size 507a66 emit.c:3468    movzx r14d,BYTE PTR [r15+rax*1]
size 507a6b emit.c:3505    lea r13,[r15+rax*1]
size 507a6f emit.c:3468    cmp r14d,0x79
size 507a73 emit.c:3468    je 507aa0 <wf_opt_emit_func+0x3e0>
size 507a75 emit.c:3468    cmp r14d,0x61
size 507a79 emit.c:3468    je 507aa0 <wf_opt_emit_func+0x3e0>
size 507a7b emit.c:3468    cmp r14d,0xd
size 507a7f emit.c:3468    jne 507a30 <wf_opt_emit_func+0x370>
size 507a81 emit.c:3468    movzx eax,BYTE PTR [r13+0x1]
size 507a86 emit.c:3468    cmp al,0x9
size 507a88 emit.c:3468    jae 507a8f <wf_opt_emit_func+0x3cf>
size 507a8a emit.c:3468    mov eax,0x8
size 507a8f emit.c:3468    movzx eax,al
size 507a92 emit.c:3468    jmp 507ac0 <wf_opt_emit_func+0x400>
size 507a94 emit.c:3468    data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
size 507aa0 emit.c:3472    movzx eax,BYTE PTR [r13+0x2]
size 507aa5 emit.c:3472    test al,0x1
size 507aa7 emit.c:3472    je 507a30 <wf_opt_emit_func+0x370>
size 507aa9 mop.h:402      shr eax,1
size 507aab emit.c:3475    jne 507ac0 <wf_opt_emit_func+0x400>
size 507aad emit.c:3475    mov eax,DWORD PTR [r13+0xc]
size 507ab1 emit.c:3477    test eax,eax
size 507ab3 emit.c:3477    je 507a30 <wf_opt_emit_func+0x370>
size 507ab9 emit.c:3477    nop DWORD PTR [rax+0x0]
size 507ac0 emit.c:3477    mov ecx,DWORD PTR [r13+0x8]
size 507ac4 mop.h:31       mov r13d,eax
size 507ac7 mop.h:31       add r13,rcx
size 507aca mop.h:32       cmp r13,0x7fff0000
size 507ad1 mop.h:32       jb 507a3f <wf_opt_emit_func+0x37f>
size 507ad7 mop.h:32       mov r13d,0x7fff0000
size 507add mop.h:32       jmp 507a3f <wf_opt_emit_func+0x37f>
size 507ae2 emit.c:3512    vextracti64x4 ymm1,zmm0,0x1
size 507ae9 emit.c:3514    shl rdi,0x20
size 507aed emit.c:3514    mov rsi,QWORD PTR [rsp]
size 507af1 emit.c:3514    movzx ebx,BYTE PTR [rsp+0x2d8]
size 507af9 emit.c:3514    mov r14,QWORD PTR [rsp+0x2d0]
size 507b01 emit.c:3512    vpaddd zmm0,zmm0,zmm1
size 507b07 emit.c:3512    vextracti128 xmm1,ymm0,0x1
size 507b0d emit.c:3512    vpaddd xmm0,xmm0,xmm1
size 507b11 emit.c:3512    vpshufd xmm1,xmm0,0xee
size 507b16 emit.c:3512    vpaddd xmm0,xmm0,xmm1
size 507b1a emit.c:3512    vpshufd xmm1,xmm0,0x55
size 507b1f emit.c:3512    vpaddd xmm0,xmm0,xmm1
size 507b23 emit.c:3512    vmovd r15d,xmm0
size 507b28 emit.c:3512    or r15,rdi
size 507b2b emit.c:3512    mov rdi,QWORD PTR [rsp+0x2b0]
indirect 508b74 emit.c:3620    cmp DWORD PTR [r15+0xb0],0x0
indirect 508b7c emit.c:3620    je 508ce8 <wf_opt_emit_func+0x1628>
indirect 508b82 emit.c:3620    mov rax,QWORD PTR [rsp]
indirect 508b86 emit.c:3620    cmp DWORD PTR [rax+0xf8],0x0
indirect 508b8d emit.c:3620    je 508ce8 <wf_opt_emit_func+0x1628>
indirect 508b93 emit.c:3620    mov rax,QWORD PTR [rsp]
indirect 508b97 emit.c:3620    mov eax,DWORD PTR [rax+0x10]
indirect 508b9a emit.c:3620    test rax,rax
indirect 508b9d emit.c:3621    je 508ce8 <wf_opt_emit_func+0x1628>
indirect 508ba3 emit.c:3621    mov edx,0x6b6cb5
indirect 508ba8 emit.c:3621    xor ecx,ecx
indirect 508baa emit.c:3621    jmp 508bbc <wf_opt_emit_func+0x14fc>
indirect 508bac emit.c:3621    nop DWORD PTR [rax+0x0]
indirect 508bb0 emit.c:3621    inc rcx
indirect 508bb3 emit.c:3621    cmp rcx,rax
indirect 508bb6 emit.c:3621    je 508ce8 <wf_opt_emit_func+0x1628>
indirect 508bbc emit.c:3621    mov rsi,QWORD PTR [rsp]
indirect 508bc0 emit.c:3624    mov r8,QWORD PTR [r15+0x40]
indirect 508bc4 emit.c:3623    mov rsi,QWORD PTR [rsi+0x30]
indirect 508bc8 emit.c:3623    mov esi,DWORD PTR [rsi+rcx*4]
indirect 508bcb emit.c:3623    lea rdi,[rsi+rsi*2]
indirect 508bcf emit.c:3623    mov rsi,QWORD PTR [r15+0x30]
indirect 508bd3 emit.c:3623    shl rdi,0x4
indirect 508bd7 emit.c:3624    mov r9d,DWORD PTR [rsi+rdi*1]
indirect 508bdb emit.c:3624    mov r10d,DWORD PTR [rsi+rdi*1+0x4]
indirect 508be0 emit.c:3624    lea r9d,[r9+r10*1-0x1]
indirect 508be5 emit.c:3624    shl r9,0x4
indirect 508be9 emit.c:3624    cmp BYTE PTR [r8+r9*1],0x4e
indirect 508bee emit.c:3625    jne 508bb0 <wf_opt_emit_func+0x14f0>
indirect 508bf0 emit.c:3625    add rsi,rdi
indirect 508bf3 emit.c:3625    mov edi,DWORD PTR [rsi+0x14]
indirect 508bf6 emit.c:3625    mov r8d,DWORD PTR [rsi+0x18]
indirect 508bfa emit.c:3625    add r8d,edi
indirect 508bfd emit.c:3625    cmp edi,r8d
indirect 508c00 emit.c:3625    jb 508c42 <wf_opt_emit_func+0x1582>
indirect 508c02 emit.c:3625    jmp 508bb0 <wf_opt_emit_func+0x14f0>
indirect 508c04 emit.c:3625    data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
indirect 508c10 emit.c:562     mov r8,QWORD PTR [rsp+0x48]
indirect 508c15 emit.c:562     mov r8,QWORD PTR [r8+0x68]
indirect 508c19 emit.c:562     mov r8d,DWORD PTR [r8+rdi*4]
indirect 508c1d emit.c:3627    mov r10,QWORD PTR [r15+0x68]
indirect 508c21 emit.c:3627    mov r9,QWORD PTR [rsp+0x68]
indirect 508c26 emit.c:3627    mov r10d,DWORD PTR [r10+rdi*4]
indirect 508c2a emit.c:3625    inc rdi
indirect 508c2d emit.c:3627    mov DWORD PTR [r9+r10*4],r8d
indirect 508c31 emit.c:3625    mov r8d,DWORD PTR [rsi+0x18]
indirect 508c35 emit.c:3625    add r8d,DWORD PTR [rsi+0x14]
indirect 508c39 emit.c:3625    cmp rdi,r8
indirect 508c3c emit.c:3625    jae 508bb0 <wf_opt_emit_func+0x14f0>
indirect 508c42 emit.c:548     mov r8,QWORD PTR [rsp+0x50]
indirect 508c47 emit.c:532     cmp DWORD PTR [r8+0xf8],0x0
indirect 508c4f emit.c:532     je 508c10 <wf_opt_emit_func+0x1550>
indirect 508c51 emit.c:532     mov r8,QWORD PTR [r8+0xe0]
indirect 508c58 emit.c:548     cmp DWORD PTR [r8+rdi*4],0x0
indirect 508c5d emit.c:562     mov r8,QWORD PTR [rsp+0x48]
indirect 508c62 emit.c:548     je 508c15 <wf_opt_emit_func+0x1555>
indirect 508c64 emit.c:548     mov r10,QWORD PTR [r8+0x68]
indirect 508c68 emit.c:548     mov r9,QWORD PTR [r8+0x30]
indirect 508c6c emit.c:548     mov r10d,DWORD PTR [r10+rdi*4]
indirect 508c70 emit.c:548     lea r10,[r10+r10*2]
indirect 508c74 emit.c:548     shl r10,0x4
indirect 508c78 emit.c:548     cmp DWORD PTR [r9+r10*1+0x10],0x2
indirect 508c7e emit.c:562     jb 508c15 <wf_opt_emit_func+0x1555>
indirect 508c80 emit.c:465     mov r8d,DWORD PTR [rsp+0x80]
indirect 508c88 emit.c:465     cmp r8d,DWORD PTR [rsp+0x84]
indirect 508c90 emit.c:465     jae 508cac <wf_opt_emit_func+0x15ec>
indirect 508c92 emit.c:468     mov r9,QWORD PTR [rsp+0x58]
indirect 508c97 emit.c:468     mov r9,QWORD PTR [r9+0x10]
indirect 508c9b emit.c:468     mov DWORD PTR [r9+r8*4],0x0
indirect 508ca3 emit.c:469     inc DWORD PTR [rsp+0x80]
indirect 508caa emit.c:470     jmp 508cc6 <wf_opt_emit_func+0x1606>
indirect 508cac emit.c:87      mov r8,QWORD PTR [rsp+0x2a8]
indirect 508cb4 emit.c:87      test r8,r8
indirect 508cb7 emit.c:87      cmove r8,rdx
indirect 508cbb emit.c:87      mov QWORD PTR [rsp+0x2a8],r8
indirect 508cc3 emit.c:87      xor r8d,r8d
indirect 508cc6 emit.c:554     mov r9,QWORD PTR [rsp+0x70]
indirect 508ccb emit.c:554     mov r10d,DWORD PTR [rsp+0x8c]
indirect 508cd3 emit.c:554     mov DWORD PTR [r9+r10*8],r8d
indirect 508cd7 emit.c:554     mov DWORD PTR [r9+r10*8+0x4],edi
indirect 508cdc emit.c:555     inc DWORD PTR [rsp+0x8c]
indirect 508ce3 emit.c:555     jmp 508c1d <wf_opt_emit_func+0x155d>
incoming 509a01 emit.c:3109    cmp DWORD PTR [rcx+rdx*1+0x8],0x0
incoming 509a06 emit.c:3109    je 509b30 <wf_opt_emit_func+0x2470>
incoming 509a0c emit.c:3109    mov rax,QWORD PTR [rsp+0x8]
incoming 509a11 emit.c:3109    cmp DWORD PTR [rax+0x10],0x1
incoming 509a15 emit.c:3109    jne 509b30 <wf_opt_emit_func+0x2470>
incoming 509a1b emit.c:3109    mov rax,QWORD PTR [rsp+0x50]
incoming 509a20 emit.c:3109    cmp DWORD PTR [rax+0xf8],0x0
incoming 509a27 emit.c:3109    je 509b30 <wf_opt_emit_func+0x2470>
incoming 509a2d emit.c:3109    mov rcx,QWORD PTR [rsp+0x8]
incoming 509a32 emit.c:3112    mov rax,QWORD PTR [r15+0x58]
incoming 509a36 emit.c:3112    mov rsi,QWORD PTR [r15+0x30]
incoming 509a3a emit.c:3112    mov ecx,DWORD PTR [rcx+0xc]
incoming 509a3d emit.c:3112    mov QWORD PTR [rsp+0x10],rsi
incoming 509a42 emit.c:3112    mov eax,DWORD PTR [rax+rcx*4]
incoming 509a45 emit.c:3112    lea rdx,[rax+rax*2]
incoming 509a49 emit.c:3112    shl rdx,0x4
incoming 509a4d emit.c:3113    mov eax,DWORD PTR [rsi+rdx*1+0x14]
incoming 509a51 emit.c:3113    mov ecx,DWORD PTR [rsi+rdx*1+0x18]
incoming 509a55 emit.c:3113    lea esi,[rcx+rax*1]
incoming 509a58 emit.c:3113    cmp eax,esi
incoming 509a5a emit.c:3113    setae sil
incoming 509a5e emit.c:3113    cmp ecx,0x2
incoming 509a61 emit.c:3113    setb dil
incoming 509a65 emit.c:3113    or dil,sil
incoming 509a68 emit.c:3113    jne 509b30 <wf_opt_emit_func+0x2470>
incoming 509a6e emit.c:3113    add QWORD PTR [rsp+0x10],rdx
incoming 509a73 emit.c:3113    lea r12,[rax+0x1]
incoming 509a77 emit.c:3113    nop WORD PTR [rax+rax*1+0x0]
incoming 509a80 emit.c:3115    mov rdx,QWORD PTR [r15+0x68]
incoming 509a84 emit.c:3115    cmp DWORD PTR [rdx+r12*4-0x4],ebx
incoming 509a89 emit.c:3115    jne 509b10 <wf_opt_emit_func+0x2450>
incoming 509a8f emit.c:538     mov rdi,QWORD PTR [rsp+0x50]
incoming 509a94 emit.c:532     cmp DWORD PTR [rdi+0xf8],0x0
incoming 509a9b emit.c:532     je 509b10 <wf_opt_emit_func+0x2450>
incoming 509a9d emit.c:532     mov rdx,QWORD PTR [rdi+0xe0]
incoming 509aa4 emit.c:532     mov edx,DWORD PTR [rdx+r12*4-0x4]
incoming 509aa9 emit.c:539     test edx,edx
incoming 509aab emit.c:539     je 509b10 <wf_opt_emit_func+0x2450>
incoming 509aad emit.c:541     mov rax,QWORD PTR [rdi+0xd8]
incoming 509ab4 emit.c:541     mov esi,DWORD PTR [rax+r12*4-0x4]
incoming 509ab9 emit.c:541     shl rsi,0x4
incoming 509abd emit.c:541     add rsi,QWORD PTR [rdi+0xe8]
incoming 509ac4 emit.c:541     lea rdi,[rsp+0x40]
incoming 509ac9 emit.c:541     vzeroupper
incoming 509acc emit.c:541     call 52b9f0 <wf_ke_ops>
incoming 509ad1 emit.c:541     mov rcx,QWORD PTR [rsp+0x10]
incoming 509ad6 emit.c:541     vmovdqa64 zmm12,ZMMWORD PTR [rip+0x1877a0] # 691280 <__rseq_flags+0x10264>
incoming 509ae0 emit.c:541     vmovdqa64 zmm11,ZMMWORD PTR [rip+0x187756] # 691240 <__rseq_flags+0x10224>
incoming 509aea emit.c:541     vmovdqa64 zmm10,ZMMWORD PTR [rip+0x18770c] # 691200 <__rseq_flags+0x101e4>
incoming 509af4 emit.c:541     vmovdqa64 zmm9,ZMMWORD PTR [rip+0x1876c2] # 6911c0 <__rseq_flags+0x101a4>
incoming 509afe emit.c:541     vpternlogd zmm13,zmm13,zmm13,0xff
incoming 509b05 emit.c:3113    mov eax,DWORD PTR [rcx+0x14]
incoming 509b08 emit.c:3113    mov ecx,DWORD PTR [rcx+0x18]
incoming 509b0b emit.c:3113    nop DWORD PTR [rax+rax*1+0x0]
incoming 509b10 emit.c:3113    cmp ecx,0x2
incoming 509b13 emit.c:3113    jb 509b30 <wf_opt_emit_func+0x2470>
incoming 509b15 emit.c:3113    lea edx,[rax+rcx*1]
incoming 509b18 emit.c:3113    cmp r12,rdx
incoming 509b1b emit.c:3113    lea r12,[r12+0x1]
incoming 509b20 emit.c:3113    jb 509a80 <wf_opt_emit_func+0x23c0>
incoming 509b26 emit.c:3113    cs nop WORD PTR [rax+rax*1+0x0]
batches 52b9f0 emit.c:3044    push rbp
batches 52b9f1 emit.c:3044    push r15
batches 52b9f3 emit.c:3044    push r14
batches 52b9f5 emit.c:3044    push r13
batches 52b9f7 emit.c:3044    push r12
batches 52b9f9 emit.c:3044    push rbx
batches 52b9fa emit.c:3044    sub rsp,0x298
batches 52ba01 emit.c:3047    xor eax,eax
batches 52ba03 emit.c:3047    sub eax,DWORD PTR [rdi+0x58]
batches 52ba06 emit.c:3049    movzx r8d,BYTE PTR [rdi+0x242]
batches 52ba0e emit.c:3050    lea r13,[rdi+0x268]
batches 52ba15 emit.c:3050    lea r12,[rdi+0x38]
batches 52ba19 emit.c:3050    lea r15,[rdi+0x3c]
batches 52ba1d emit.c:3050    lea rbp,[rdi+0x20]
batches 52ba21 emit.c:3050    lea rcx,[rsi+0x1]
batches 52ba25 emit.c:3050    mov ebx,0x4
batches 52ba2a emit.c:3050    mov r11d,edx
batches 52ba2d emit.c:3050    mov r9,rsi
batches 52ba30 emit.c:3050    mov r10,rdi
batches 52ba33 emit.c:3050    xor r14d,r14d
batches 52ba36 emit.c:3050    mov DWORD PTR [rsp+0x1c],edx
batches 52ba3a emit.c:3050    mov QWORD PTR [rsp+0x30],rsi
batches 52ba3f emit.c:3050    mov QWORD PTR [rsp+0x38],rdi
batches 52ba44 emit.c:3050    mov QWORD PTR [rsp+0x10],rbp
batches 52ba49 emit.c:3050    mov QWORD PTR [rsp+0x88],rcx
batches 52ba51 emit.c:3050    mov QWORD PTR [rsp+0x28],r13
batches 52ba56 emit.c:3050    mov QWORD PTR [rsp+0x8],r12
batches 52ba5b emit.c:3050    mov QWORD PTR [rsp+0x20],r15
batches 52ba60 emit.c:3047    vpbroadcastd zmm0,eax
batches 52ba66 emit.c:3047    mov BYTE PTR [rsp+0x3],r8b
batches 52ba6b emit.c:3047    vmovdqu64 ZMMWORD PTR [rsp+0x250],zmm0
batches 52ba76 emit.c:3047    jmp 52ba91 <wf_ke_ops+0xa1>
batches 52ba78 emit.c:3047    nop DWORD PTR [rax+rax*1+0x0]
batches 52ba80 emit.c:87      mov QWORD PTR [r13+0x0],0x6b6cce
batches 52ba88 emit.c:3050    cmp r14d,r11d
batches 52ba8b emit.c:3050    jae 534de8 <wf_ke_ops+0x93f8>
batches 52ba91 emit.c:3050    cmp QWORD PTR [r13+0x0],0x0
batches 52ba96 emit.c:3050    jne 534de8 <wf_ke_ops+0x93f8>
batches 52ba9c emit.c:3052    mov ecx,DWORD PTR [r12]
batches 52baa0 emit.c:3053    lea eax,[rcx+0x4]
batches 52baa3 emit.c:3053    cmp eax,DWORD PTR [r15]
batches 52baa6 emit.c:3053    ja 52ba80 <wf_ke_ops+0x90>
batches 52baa8 emit.c:3059    mov eax,r11d
batches 52baab emit.c:3059    sub eax,r14d
batches 52baae emit.c:3059    cmp eax,0x4
batches 52bab1 emit.c:3059    cmovae eax,ebx
batches 52bab4 emit.c:3059    xor edx,edx
batches 52bab6 emit.c:3061    test r8b,r8b
batches 52bab9 emit.c:3061    jne 52bad7 <wf_ke_ops+0xe7>
batches 52babb emit.c:3061    mov esi,r14d
batches 52babe emit.c:3061    shl rsi,0x4
batches 52bac2 emit.c:3061    movzx edi,BYTE PTR [r9+rsi*1]
batches 52bac7 emit.c:3061    and edi,0x7f
batches 52baca emit.c:3061    cmp BYTE PTR [rdi+0x6a83c0],0x0
batches 52bad1 emit.c:3061    je 52bb9c <wf_ke_ops+0x1ac>
batches 52bad7 emit.c:3074    cmp edx,eax
batches 52bad9 emit.c:3074    jae 52bc40 <wf_ke_ops+0x250>
batches 52bb9c emit.c:3063    lea edx,[rax+rax*1]
batches 52bb9f emit.c:3063    mov edi,0xffffffff
batches 52bba4 emit.c:3063    add rsi,r9
batches 52bba7 emit.c:3065    vmovdqa64 zmm1,ZMMWORD PTR [rip+0x16834f] # 693f00 <__rseq_flags+0x12ee4>
batches 52bbb1 emit.c:3070    mov r8,rcx
batches 52bbb4 emit.c:3070    shl r8,0x4
batches 52bbb8 emit.c:3063    shlx edx,edi,edx
batches 52bbbd emit.c:3063    mov rdi,QWORD PTR [rsp+0x10]
batches 52bbc2 emit.c:3063    not dl
batches 52bbc4 emit.c:3064    kmovd k1,edx
batches 52bbc8 emit.c:3064    vmovdqu64 zmm0{k1}{z},ZMMWORD PTR [rsi]
batches 52bbce emit.c:3070    mov rdi,QWORD PTR [rdi]
batches 52bbd1 emit.c:3065    vpermt2b zmm1,zmm0,ZMMWORD PTR [rip+0x168365] # 693f40 <__rseq_flags+0x12f24>
batches 52bbdb emit.c:3066    vptestmd k0,zmm1,DWORD BCST [rip+0x17efc7] # 6aabac <max.0+0x39c>
batches 52bbe5 emit.c:3066    kmovd edx,k0
batches 52bbe9 emit.c:3067    vptestmd k0,zmm0,DWORD BCST [rip+0x17efb5] # 6aaba8 <max.0+0x398>
batches 52bbf3 emit.c:3066    and edx,0x1111
batches 52bbf9 emit.c:3069    or edx,0x10000
batches 52bbff emit.c:3069    tzcnt edx,edx
batches 52bc03 emit.c:3069    shr edx,0x2
batches 52bc06 emit.c:3071    add ecx,edx
batches 52bc08 emit.c:3072    add r14d,edx
batches 52bc0b emit.c:3067    kmovd esi,k0
batches 52bc0f emit.c:3067    and esi,0x1111
batches 52bc15 emit.c:3070    shl esi,0x2
batches 52bc18 emit.c:3070    kmovd k1,esi
batches 52bc1c emit.c:3070    vpaddd zmm0{k1},zmm0,ZMMWORD PTR [rsp+0x250]
batches 52bc27 emit.c:3070    vmovdqu64 ZMMWORD PTR [rdi+r8*1],zmm0
batches 52bc2e emit.c:3070    movzx r8d,BYTE PTR [rsp+0x3]
batches 52bc34 emit.c:3071    mov DWORD PTR [r12],ecx
batches 52bc38 emit.c:3074    cmp edx,eax
batches 52bc3a emit.c:3074    jb 52badf <wf_ke_ops+0xef>
batches 52bc40 emit.c:3074    jmp 52ba88 <wf_ke_ops+0x98>
batches 534de8 emit.c:3077    add rsp,0x298
batches 534def emit.c:3077    pop rbx
batches 534df0 emit.c:3077    pop r12
batches 534df2 emit.c:3077    pop r13
batches 534df4 emit.c:3077    pop r14
batches 534df6 emit.c:3077    pop r15
batches 534df8 emit.c:3077    pop rbp
batches 534df9 emit.c:3077    vzeroupper
batches 534dfc emit.c:3077    ret
