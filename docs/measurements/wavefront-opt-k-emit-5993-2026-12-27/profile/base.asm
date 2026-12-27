support 5077e8 emit.c:3435    cmp DWORD PTR [r11+0x14],0x41
support 5077ed emit.c:3435    mov eax,DWORD PTR [r11+0x50]
support 5077f1 emit.c:3435    setb dl
support 5077f4 emit.c:3435    cmovae r10,rcx
support 5077f8 emit.c:3435    test rax,rax
support 5077fb emit.c:3435    setne cl
support 5077fe emit.c:3437    and cl,dl
support 507800 emit.c:3437    cmp cl,0x1
support 507803 emit.c:3437    jne 507859 <wf_opt_emit_func+0x199>
support 507805 emit.c:3437    mov rdx,QWORD PTR [r11+0x40]
support 507809 emit.c:3437    mov r9d,0x1
support 50780f emit.c:3437    mov r8d,0x6b6aff
support 507815 emit.c:3437    xor edi,edi
support 507817 emit.c:3437    jmp 507834 <wf_opt_emit_func+0x174>
support 507819 emit.c:3437    nop DWORD PTR [rax+0x0]
support 507820 emit.c:3437    xor r10d,r10d
support 507823 emit.c:3437    cmp r9,rax
support 507826 emit.c:3437    jae 507859 <wf_opt_emit_func+0x199>
support 507828 emit.c:3437    add rdi,0x10
support 50782c emit.c:3437    inc r9
support 50782f emit.c:3437    test r10,r10
support 507832 emit.c:3437    jne 507859 <wf_opt_emit_func+0x199>
support 507834 emit.c:3440    cmp BYTE PTR [rdx+rdi*1],0x7
support 507838 emit.c:3440    jne 507820 <wf_opt_emit_func+0x160>
support 50783a emit.c:3440    cmp DWORD PTR [rdx+rdi*1+0x4],0xffffffff
support 50783f emit.c:3440    jne 507820 <wf_opt_emit_func+0x160>
support 507841 emit.c:3440    mov rcx,QWORD PTR [r11+0x48]
support 507845 emit.c:3440    mov r10d,0x0
support 50784b emit.c:3440    cmp DWORD PTR [rcx+rdi*1+0x4],0x11
support 507850 emit.c:3440    cmovae r10,r8
support 507854 emit.c:3437    cmp r9,rax
support 507857 emit.c:3437    jb 507828 <wf_opt_emit_func+0x168>
size 50786f emit.c:3466    mov r8d,DWORD PTR [rsi+0xd0]
size 507876 emit.c:3466    test r8,r8
size 507879 emit.c:3473    je 507898 <wf_opt_emit_func+0x1d8>
size 50787b emit.c:3473    mov rax,QWORD PTR [rsi+0xc0]
size 507882 emit.c:3473    cmp r8d,0x1
size 507886 emit.c:3473    jne 5078a4 <wf_opt_emit_func+0x1e4>
size 507888 emit.c:3473    xor edi,edi
size 50788a emit.c:3473    xor esi,esi
size 50788c emit.c:3473    xor ebx,ebx
size 50788e emit.c:3473    xor r15d,r15d
size 507891 emit.c:3473    xor ecx,ecx
size 507893 emit.c:3473    jmp 507ad9 <wf_opt_emit_func+0x419>
size 507898 emit.c:3473    xor ecx,ecx
size 50789a emit.c:3473    xor r15d,r15d
size 50789d emit.c:3473    xor esi,esi
size 50789f emit.c:3473    jmp 507bb8 <wf_opt_emit_func+0x4f8>
size 5078a4 emit.c:3473    mov QWORD PTR [rsp+0x48],r8
size 5078a9 emit.c:3473    and r8d,0xfffffffe
size 5078ad emit.c:3473    xor edi,edi
size 5078af emit.c:3473    mov QWORD PTR [rsp+0x8],rax
size 5078b4 emit.c:3473    mov r11,rax
size 5078b7 emit.c:3473    xor esi,esi
size 5078b9 emit.c:3473    xor ebx,ebx
size 5078bb emit.c:3473    xor r15d,r15d
size 5078be emit.c:3473    xor ecx,ecx
size 5078c0 emit.c:3473    jmp 5078fd <wf_opt_emit_func+0x23d>
size 5078c2 emit.c:3473    data16 data16 data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
size 5078d0 emit.c:3485    cmp BYTE PTR [r11+0x11],0x10
size 5078d5 emit.c:3485    sete cl
size 5078d8 emit.c:3485    add esi,ebp
size 5078da emit.c:3485    or r15b,r12b
size 5078dd emit.c:3485    add r10d,r9d
size 5078e0 emit.c:3473    add rdi,0x2
size 5078e4 emit.c:3473    add r11,0x20
size 5078e8 emit.c:3473    mov eax,esi
size 5078ea emit.c:3473    add eax,edx
size 5078ec emit.c:3473    mov esi,r10d
size 5078ef emit.c:3473    or r15b,r14b
size 5078f2 emit.c:3473    add esi,eax
size 5078f4 emit.c:3473    cmp r8,rdi
size 5078f7 emit.c:3473    je 507ac0 <wf_opt_emit_func+0x400>
size 5078fd emit.c:3476    movzx edx,BYTE PTR [r11]
size 507901 emit.c:3476    cmp edx,0x79
size 507904 emit.c:3476    je 507930 <wf_opt_emit_func+0x270>
size 507906 emit.c:3476    cmp edx,0x61
size 507909 emit.c:3476    je 507930 <wf_opt_emit_func+0x270>
size 50790b emit.c:3476    cmp edx,0xd
size 50790e emit.c:3476    jne 507980 <wf_opt_emit_func+0x2c0>
size 507910 emit.c:3478    movzx eax,BYTE PTR [r11+0x1]
size 507915 emit.c:3478    mov r9d,0x8
size 50791b emit.c:3478    cmp al,0x9
size 50791d emit.c:3478    cmovb eax,r9d
size 507921 emit.c:3478    movzx eax,al
size 507924 emit.c:3478    jmp 507950 <wf_opt_emit_func+0x290>
size 507926 emit.c:3478    cs nop WORD PTR [rax+rax*1+0x0]
size 507930 emit.c:3476    movzx eax,BYTE PTR [r11+0x2]
size 507935 emit.c:3478    test al,0x1
size 507937 emit.c:3478    je 507980 <wf_opt_emit_func+0x2c0>
size 507939 mop.h:402      shr eax,1
size 50793b emit.c:3478    jne 507950 <wf_opt_emit_func+0x290>
size 50793d emit.c:3478    mov eax,DWORD PTR [r11+0xc]
size 507941 emit.c:3480    test eax,eax
size 507943 emit.c:3480    je 507980 <wf_opt_emit_func+0x2c0>
size 507945 emit.c:3480    data16 cs nop WORD PTR [rax+rax*1+0x0]
size 507950 emit.c:3480    mov r9d,DWORD PTR [r11+0x8]
size 507954 mop.h:31       mov eax,eax
size 507956 mop.h:31       add rax,r9
size 507959 mop.h:32       mov r9d,0x7fff0000
size 50795f mop.h:32       cmp rax,0x7fff0000
size 507965 mop.h:32       cmovae rax,r9
size 507969 emit.c:3481    lea r9d,[rdx-0x6f]
size 50796d emit.c:3481    xor ebp,ebp
size 50796f emit.c:3481    cmp r9b,0xc
size 507973 emit.c:3481    jbe 507997 <wf_opt_emit_func+0x2d7>
size 507975 emit.c:3481    jmp 5079a3 <wf_opt_emit_func+0x2e3>
size 507977 emit.c:3481    nop WORD PTR [rax+rax*1+0x0]
size 507980 emit.c:3480    xor eax,eax
size 507982 emit.c:3480    cmp edx,0x7b
size 507985 emit.c:3480    sete al
size 507988 emit.c:3480    shl eax,0x4
size 50798b emit.c:3481    lea r9d,[rdx-0x6f]
size 50798f emit.c:3481    xor ebp,ebp
size 507991 emit.c:3481    cmp r9b,0xc
size 507995 emit.c:3481    ja 5079a3 <wf_opt_emit_func+0x2e3>
size 507997 emit.c:3481    movzx r9d,r9b
size 50799b emit.c:3481    movzx ebp,BYTE PTR [r9+0x6a8a44]
size 5079a3 emit.c:3483    cmp eax,ebx
size 5079a5 emit.c:3483    mov r13b,0x1
size 5079a8 emit.c:3483    cmova ebx,eax
size 5079ab emit.c:3483    cmp rdx,0x6e
size 5079af emit.c:3483    sete r12b
size 5079b3 emit.c:3485    test cl,0x1
size 5079b6 emit.c:3485    jne 5079d3 <wf_opt_emit_func+0x313>
size 5079b8 emit.c:3485    cmp edx,0xe
size 5079bb emit.c:3485    jne 5079d0 <wf_opt_emit_func+0x310>
size 5079bd emit.c:3485    cmp BYTE PTR [r11+0x1],0x10
size 5079c2 emit.c:3485    sete r13b
size 5079c6 emit.c:3485    jmp 5079d3 <wf_opt_emit_func+0x313>
size 5079c8 emit.c:3485    nop DWORD PTR [rax+rax*1+0x0]
size 5079d0 emit.c:3485    xor r13d,r13d
size 5079d3 emit.c:3485    and edx,0x7f
size 5079d6 emit.c:3476    movzx eax,BYTE PTR [r11+0x10]
size 5079db emit.c:3476    movzx edx,BYTE PTR [rdx+0x6a8240]
size 5079e2 emit.c:3476    cmp eax,0x79
size 5079e5 emit.c:3476    je 507a10 <wf_opt_emit_func+0x350>
size 5079e7 emit.c:3476    cmp eax,0x61
size 5079ea emit.c:3476    je 507a10 <wf_opt_emit_func+0x350>
size 5079ec emit.c:3476    cmp eax,0xd
size 5079ef emit.c:3476    jne 507a60 <wf_opt_emit_func+0x3a0>
size 5079f1 emit.c:3478    movzx r9d,BYTE PTR [r11+0x11]
size 5079f6 emit.c:3478    mov ecx,0x8
size 5079fb emit.c:3478    cmp r9b,0x9
size 5079ff emit.c:3478    cmovb r9d,ecx
size 507a03 emit.c:3478    movzx r9d,r9b
size 507a07 emit.c:3478    jmp 507a30 <wf_opt_emit_func+0x370>
size 507a09 emit.c:3478    nop DWORD PTR [rax+0x0]
size 507a10 emit.c:3476    movzx r9d,BYTE PTR [r11+0x12]
size 507a15 emit.c:3478    test r9b,0x1
size 507a19 emit.c:3478    je 507a60 <wf_opt_emit_func+0x3a0>
size 507a1b mop.h:402      shr r9d,1
size 507a1e emit.c:3478    jne 507a30 <wf_opt_emit_func+0x370>
size 507a20 emit.c:3478    mov r9d,DWORD PTR [r11+0x1c]
size 507a24 emit.c:3480    test r9d,r9d
size 507a27 emit.c:3480    je 507a60 <wf_opt_emit_func+0x3a0>
size 507a29 emit.c:3480    nop DWORD PTR [rax+0x0]
size 507a30 emit.c:3480    mov r10d,DWORD PTR [r11+0x18]
size 507a34 mop.h:31       mov r14d,r9d
size 507a37 mop.h:32       mov ecx,0x7fff0000
size 507a3c mop.h:31       add r14,r10
size 507a3f mop.h:32       cmp r14,0x7fff0000
size 507a46 mop.h:32       cmovae r14,rcx
size 507a4a emit.c:3481    lea r9d,[rax-0x6f]
size 507a4e emit.c:3481    xor r10d,r10d
size 507a51 emit.c:3481    cmp r9b,0xc
size 507a55 emit.c:3481    jbe 507a7b <wf_opt_emit_func+0x3bb>
size 507a57 emit.c:3481    jmp 507a87 <wf_opt_emit_func+0x3c7>
size 507a59 emit.c:3481    nop DWORD PTR [rax+0x0]
size 507a60 emit.c:3480    xor r14d,r14d
size 507a63 emit.c:3480    cmp eax,0x7b
size 507a66 emit.c:3480    sete r14b
size 507a6a emit.c:3480    shl r14d,0x4
size 507a6e emit.c:3481    lea r9d,[rax-0x6f]
size 507a72 emit.c:3481    xor r10d,r10d
size 507a75 emit.c:3481    cmp r9b,0xc
size 507a79 emit.c:3481    ja 507a87 <wf_opt_emit_func+0x3c7>
size 507a7b emit.c:3481    movzx r9d,r9b
size 507a7f emit.c:3481    movzx r10d,BYTE PTR [r9+0x6a8a44]
size 507a87 emit.c:3482    mov r9d,eax
size 507a8a emit.c:3482    and r9d,0x7f
size 507a8e emit.c:3483    cmp r14d,ebx
size 507a91 emit.c:3483    mov cl,0x1
size 507a93 emit.c:3482    movzx r9d,BYTE PTR [r9+0x6a8240]
size 507a9b emit.c:3483    cmova ebx,r14d
size 507a9f emit.c:3483    cmp rax,0x6e
size 507aa3 emit.c:3483    sete r14b
size 507aa7 emit.c:3485    test r13b,r13b
size 507aaa emit.c:3485    jne 5078d8 <wf_opt_emit_func+0x218>
size 507ab0 emit.c:3485    cmp eax,0xe
size 507ab3 emit.c:3485    je 5078d0 <wf_opt_emit_func+0x210>
size 507ab9 emit.c:3485    xor ecx,ecx
size 507abb emit.c:3485    jmp 5078d8 <wf_opt_emit_func+0x218>
size 507ac0 emit.c:3485    mov r8,QWORD PTR [rsp+0x48]
size 507ac5 emit.c:3485    mov r11,QWORD PTR [rsp+0x30]
size 507aca emit.c:3485    mov rax,QWORD PTR [rsp+0x8]
size 507acf emit.c:3476    test r8b,0x1
size 507ad3 emit.c:3476    je 507bb2 <wf_opt_emit_func+0x4f2>
size 507ad9 emit.c:3475    shl rdi,0x4
size 507add emit.c:3475    mov r10,r8
size 507ae0 emit.c:3475    lea rdx,[rax+rdi*1]
size 507ae4 emit.c:3476    movzx eax,BYTE PTR [rax+rdi*1]
size 507ae8 emit.c:3476    cmp eax,0x79
size 507aeb emit.c:3476    je 507b0f <wf_opt_emit_func+0x44f>
size 507aed emit.c:3476    cmp eax,0x61
size 507af0 emit.c:3476    je 507b0f <wf_opt_emit_func+0x44f>
size 507af2 emit.c:3476    cmp eax,0xd
size 507af5 emit.c:3476    jne 507b4d <wf_opt_emit_func+0x48d>
size 507af7 emit.c:3478    movzx edi,BYTE PTR [rdx+0x1]
size 507afb emit.c:3478    mov r8d,0x8
size 507b01 emit.c:3478    cmp dil,0x9
size 507b05 emit.c:3478    cmovae r8d,edi
size 507b09 emit.c:3478    movzx edi,r8b
size 507b0d emit.c:3478    jmp 507b24 <wf_opt_emit_func+0x464>
size 507b0f emit.c:3476    movzx edi,BYTE PTR [rdx+0x2]
size 507b13 emit.c:3478    test dil,0x1
size 507b17 emit.c:3478    je 507b4d <wf_opt_emit_func+0x48d>
size 507b19 mop.h:402      shr edi,1
size 507b1b emit.c:3478    jne 507b24 <wf_opt_emit_func+0x464>
size 507b1d emit.c:3478    mov edi,DWORD PTR [rdx+0xc]
size 507b20 emit.c:3480    test edi,edi
size 507b22 emit.c:3480    je 507b4d <wf_opt_emit_func+0x48d>
size 507b24 emit.c:3480    mov r8d,DWORD PTR [rdx+0x8]
size 507b28 mop.h:31       mov r9d,edi
size 507b2b mop.h:32       mov edi,0x7fff0000
size 507b30 mop.h:31       add r9,r8
size 507b33 mop.h:32       cmp r9,0x7fff0000
size 507b3a mop.h:32       cmovb rdi,r9
size 507b3e emit.c:3481    lea r9d,[rax-0x6f]
size 507b42 emit.c:3481    xor r8d,r8d
size 507b45 emit.c:3481    cmp r9b,0xc
size 507b49 emit.c:3481    jbe 507b66 <wf_opt_emit_func+0x4a6>
size 507b4b emit.c:3481    jmp 507b72 <wf_opt_emit_func+0x4b2>
size 507b4d emit.c:3480    xor edi,edi
size 507b4f emit.c:3480    cmp eax,0x7b
size 507b52 emit.c:3480    sete dil
size 507b56 emit.c:3480    shl edi,0x4
size 507b59 emit.c:3481    lea r9d,[rax-0x6f]
size 507b5d emit.c:3481    xor r8d,r8d
size 507b60 emit.c:3481    cmp r9b,0xc
size 507b64 emit.c:3481    ja 507b72 <wf_opt_emit_func+0x4b2>
size 507b66 emit.c:3481    movzx r8d,r9b
size 507b6a emit.c:3481    movzx r8d,BYTE PTR [r8+0x6a8a44]
size 507b72 emit.c:3482    add r8d,esi
size 507b75 emit.c:3482    mov esi,eax
size 507b77 emit.c:3482    and esi,0x7f
size 507b7a emit.c:3482    movzx esi,BYTE PTR [rsi+0x6a8240]
size 507b81 emit.c:3482    add esi,r8d
size 507b84 emit.c:3483    cmp edi,ebx
size 507b86 emit.c:3483    cmova ebx,edi
size 507b89 emit.c:3483    cmp rax,0x6e
size 507b8d emit.c:3483    sete dil
size 507b91 emit.c:3484    or r15b,dil
size 507b94 emit.c:3485    test cl,cl
size 507b96 emit.c:3485    je 507b9f <wf_opt_emit_func+0x4df>
size 507b98 emit.c:3485    mov cl,0x1
size 507b9a emit.c:3485    mov r8,r10
size 507b9d emit.c:3485    jmp 507bb2 <wf_opt_emit_func+0x4f2>
size 507b9f emit.c:3485    mov r8,r10
size 507ba2 emit.c:3485    cmp eax,0xe
size 507ba5 emit.c:3485    jne 507bb0 <wf_opt_emit_func+0x4f0>
size 507ba7 emit.c:3485    cmp BYTE PTR [rdx+0x1],0x10
size 507bab emit.c:3485    sete cl
size 507bae emit.c:3485    jmp 507bb2 <wf_opt_emit_func+0x4f2>
size 507bb0 emit.c:3485    xor ecx,ecx
indirect 508cb7 emit.c:3562    mov edi,DWORD PTR [r15+0x10]
indirect 508cbb emit.c:3562    test edi,edi
indirect 508cbd emit.c:3562    je 508ddd <wf_opt_emit_func+0x171d>
indirect 508cc3 emit.c:3562    mov ecx,0x6b6b25
indirect 508cc8 emit.c:3562    xor eax,eax
indirect 508cca emit.c:3562    jmp 508ce2 <wf_opt_emit_func+0x1622>
indirect 508ccc emit.c:3562    nop DWORD PTR [rax+0x0]
indirect 508cd0 emit.c:3562    mov edi,DWORD PTR [r15+0x10]
indirect 508cd4 emit.c:3562    inc rax
indirect 508cd7 emit.c:3562    mov edx,edi
indirect 508cd9 emit.c:3562    cmp rax,rdx
indirect 508cdc emit.c:3562    jae 508ddd <wf_opt_emit_func+0x171d>
indirect 508ce2 emit.c:3564    mov rdx,QWORD PTR [r15+0x30]
indirect 508ce6 emit.c:3565    mov r8,QWORD PTR [r11+0x40]
indirect 508cea emit.c:3564    mov edx,DWORD PTR [rdx+rax*4]
indirect 508ced emit.c:3564    lea rsi,[rdx+rdx*2]
indirect 508cf1 emit.c:3564    mov rdx,QWORD PTR [r11+0x30]
indirect 508cf5 emit.c:3564    shl rsi,0x4
indirect 508cf9 emit.c:3565    mov r9d,DWORD PTR [rdx+rsi*1]
indirect 508cfd emit.c:3565    mov r10d,DWORD PTR [rdx+rsi*1+0x4]
indirect 508d02 emit.c:3565    lea r9d,[r9+r10*1-0x1]
indirect 508d07 emit.c:3565    shl r9,0x4
indirect 508d0b emit.c:3565    cmp BYTE PTR [r8+r9*1],0x4e
indirect 508d10 emit.c:3566    jne 508cd4 <wf_opt_emit_func+0x1614>
indirect 508d12 emit.c:3566    add rdx,rsi
indirect 508d15 emit.c:3566    mov esi,DWORD PTR [rdx+0x14]
indirect 508d18 emit.c:3566    mov r8d,DWORD PTR [rdx+0x18]
indirect 508d1c emit.c:3566    add r8d,esi
indirect 508d1f emit.c:3566    cmp esi,r8d
indirect 508d22 emit.c:3566    jb 508d78 <wf_opt_emit_func+0x16b8>
indirect 508d24 emit.c:3566    jmp 508cd4 <wf_opt_emit_func+0x1614>
indirect 508d26 emit.c:468     lea r8d,[rdi+0x1]
indirect 508d2a emit.c:468     mov DWORD PTR [rsp+0xa0],r8d
indirect 508d32 emit.c:548     mov r8,QWORD PTR [rsp+0x90]
indirect 508d3a emit.c:548     mov r9d,DWORD PTR [rsp+0xac]
indirect 508d42 emit.c:548     mov DWORD PTR [r8+r9*8],edi
indirect 508d46 emit.c:548     mov DWORD PTR [r8+r9*8+0x4],esi
indirect 508d4b emit.c:549     inc DWORD PTR [rsp+0xac]
indirect 508d52 emit.c:3568    mov r9,QWORD PTR [r11+0x68]
indirect 508d56 emit.c:3568    mov r8,QWORD PTR [rsp+0x88]
indirect 508d5e emit.c:3568    mov r9d,DWORD PTR [r9+rsi*4]
indirect 508d62 emit.c:3566    inc rsi
indirect 508d65 emit.c:3568    mov DWORD PTR [r8+r9*4],edi
indirect 508d69 emit.c:3566    mov edi,DWORD PTR [rdx+0x18]
indirect 508d6c emit.c:3566    add edi,DWORD PTR [rdx+0x14]
indirect 508d6f emit.c:3566    cmp rsi,rdi
indirect 508d72 emit.c:3566    jae 508cd0 <wf_opt_emit_func+0x1610>
indirect 508d78 emit.c:538     mov r9,QWORD PTR [rsp+0x70]
indirect 508d7d emit.c:544     mov r8,QWORD PTR [rsp+0x68]
indirect 508d82 emit.c:544     mov rdi,QWORD PTR [r8+0x68]
indirect 508d86 emit.c:538     mov r9,QWORD PTR [r9+0xe0]
indirect 508d8d emit.c:544     mov edi,DWORD PTR [rdi+rsi*4]
indirect 508d90 emit.c:538     cmp DWORD PTR [r9+rsi*4],0x0
indirect 508d95 emit.c:538     je 508d52 <wf_opt_emit_func+0x1692>
indirect 508d97 emit.c:538     mov r8,QWORD PTR [r8+0x30]
indirect 508d9b emit.c:538     lea r9,[rdi+rdi*2]
indirect 508d9f emit.c:538     shl r9,0x4
indirect 508da3 emit.c:538     cmp DWORD PTR [r8+r9*1+0x10],0x2
indirect 508da9 emit.c:545     jb 508d52 <wf_opt_emit_func+0x1692>
indirect 508dab emit.c:465     mov edi,DWORD PTR [rsp+0xa0]
indirect 508db2 emit.c:465     cmp edi,DWORD PTR [rsp+0xa4]
indirect 508db9 emit.c:465     jb 508d26 <wf_opt_emit_func+0x1666>
indirect 508dbf emit.c:87      mov rdi,QWORD PTR [rsp+0x2d8]
indirect 508dc7 emit.c:87      test rdi,rdi
indirect 508dca emit.c:87      cmove rdi,rcx
indirect 508dce emit.c:87      mov QWORD PTR [rsp+0x2d8],rdi
indirect 508dd6 emit.c:87      xor edi,edi
indirect 508dd8 emit.c:87      jmp 508d32 <wf_opt_emit_func+0x1672>
incoming 50a954 emit.c:3088    cmp DWORD PTR [rcx+rdx*1+0x10],0x1
incoming 50a959 emit.c:3088    jne 50aa00 <wf_opt_emit_func+0x3340>
incoming 50a95f emit.c:3088    mov rcx,QWORD PTR [rsp+0x10]
incoming 50a964 emit.c:3091    mov rax,QWORD PTR [rbx+0x58]
incoming 50a968 emit.c:3091    mov r12,QWORD PTR [rbx+0x30]
incoming 50a96c emit.c:3091    mov ecx,DWORD PTR [rcx+0xc]
incoming 50a96f emit.c:3091    mov eax,DWORD PTR [rax+rcx*4]
incoming 50a972 emit.c:3091    lea rdx,[rax+rax*2]
incoming 50a976 emit.c:3091    shl rdx,0x4
incoming 50a97a emit.c:3092    mov eax,DWORD PTR [r12+rdx*1+0x14]
incoming 50a97f emit.c:3092    mov ecx,DWORD PTR [r12+rdx*1+0x18]
incoming 50a984 emit.c:3092    lea esi,[rcx+rax*1]
incoming 50a987 emit.c:3092    cmp eax,esi
incoming 50a989 emit.c:3092    setae sil
incoming 50a98d emit.c:3092    cmp ecx,0x2
incoming 50a990 emit.c:3092    setb r8b
incoming 50a994 emit.c:3092    or r8b,sil
incoming 50a997 emit.c:3092    jne 50aa00 <wf_opt_emit_func+0x3340>
incoming 50a999 emit.c:3092    add r12,rdx
incoming 50a99c emit.c:3092    lea r14,[rax+0x1]
incoming 50a9a0 emit.c:3094    mov rdx,QWORD PTR [rbx+0x68]
incoming 50a9a4 emit.c:3094    cmp DWORD PTR [rdx+r14*4-0x4],r15d
incoming 50a9a9 emit.c:3094    jne 50a9ea <wf_opt_emit_func+0x332a>
incoming 50a9ab emit.c:532     mov rax,QWORD PTR [rsp+0x70]
incoming 50a9b0 emit.c:532     mov rcx,QWORD PTR [rax+0xd8]
incoming 50a9b7 emit.c:532     mov rdx,QWORD PTR [rax+0xe0]
incoming 50a9be emit.c:532     mov esi,DWORD PTR [rcx+r14*4-0x4]
incoming 50a9c3 emit.c:532     mov edx,DWORD PTR [rdx+r14*4-0x4]
incoming 50a9c8 emit.c:532     shl rsi,0x4
incoming 50a9cc emit.c:532     add rsi,QWORD PTR [rax+0xe8]
incoming 50a9d3 emit.c:532     vzeroupper
incoming 50a9d6 emit.c:532     call 52bf20 <wf_ke_ops>
incoming 50a9db emit.c:3092    mov eax,DWORD PTR [r12+0x14]
incoming 50a9e0 emit.c:3092    mov ecx,DWORD PTR [r12+0x18]
incoming 50a9e5 emit.c:3092    lea rdi,[rsp+0x60]
incoming 50a9ea emit.c:3092    cmp ecx,0x2
incoming 50a9ed emit.c:3092    jb 50aa00 <wf_opt_emit_func+0x3340>
incoming 50a9ef emit.c:3092    lea edx,[rax+rcx*1]
incoming 50a9f2 emit.c:3092    cmp r14,rdx
incoming 50a9f5 emit.c:3092    lea r14,[r14+0x1]
incoming 50a9f9 emit.c:3092    jb 50a9a0 <wf_opt_emit_func+0x32e0>
incoming 50a9fb emit.c:3092    nop DWORD PTR [rax+rax*1+0x0]
batches 52bf20 emit.c:3035    test edx,edx
batches 52bf22 emit.c:3035    je 535473 <wf_ke_ops+0x9553>
batches 52bf28 emit.c:3035    push rbp
batches 52bf29 emit.c:3035    push r15
batches 52bf2b emit.c:3035    push r14
batches 52bf2d emit.c:3035    push r13
batches 52bf2f emit.c:3035    push r12
batches 52bf31 emit.c:3035    push rbx
batches 52bf32 emit.c:3035    sub rsp,0x318
batches 52bf39 emit.c:3035    mov rax,QWORD PTR [rdi+0x260]
batches 52bf40 emit.c:3035    vpbroadcastd zmm5,DWORD PTR [rip+0x17ead2] # 6aaa1c <max.0+0x38c>
batches 52bf4a emit.c:3035    vbroadcasti32x4 zmm6,XMMWORD PTR [rip+0x17e2ac] # 6aa200 <wf_b2_soa_ret_reg_lut+0x10e0>
batches 52bf54 emit.c:3035    lea r13,[rdi+0x278]
batches 52bf5b emit.c:3035    lea r12,[rdi+0x38]
batches 52bf5f emit.c:3035    lea r15,[rdi+0x3c]
batches 52bf63 emit.c:3035    lea r9,[rdi+0x20]
batches 52bf67 emit.c:3035    mov r11d,edx
batches 52bf6a emit.c:3035    mov r8,rsi
batches 52bf6d emit.c:3035    mov r10,rdi
batches 52bf70 emit.c:3035    xor ebx,ebx
batches 52bf72 emit.c:3035    mov DWORD PTR [rsp+0x24],edx
batches 52bf76 emit.c:3035    mov QWORD PTR [rsp+0x30],rsi
batches 52bf7b emit.c:3035    mov QWORD PTR [rsp+0x38],rdi
batches 52bf80 emit.c:3035    mov QWORD PTR [rsp+0x28],r9
batches 52bf85 emit.c:3035    mov QWORD PTR [rsp+0x18],r13
batches 52bf8a emit.c:3035    mov QWORD PTR [rsp+0x40],r12
batches 52bf8f emit.c:3035    mov QWORD PTR [rsp+0x10],r15
batches 52bf94 emit.c:3035    vmovdqa64 zmm2,ZMMWORD PTR [rax]
batches 52bf9a emit.c:3035    vmovdqa64 zmm3,ZMMWORD PTR [rax+0x40]
batches 52bfa1 emit.c:3035    xor eax,eax
batches 52bfa3 emit.c:3035    sub eax,DWORD PTR [rdi+0x58]
batches 52bfa6 emit.c:3035    vpbroadcastd zmm4,eax
batches 52bfac emit.c:3035    lea rax,[rsi+0x1]
batches 52bfb0 emit.c:3035    mov QWORD PTR [rsp+0x148],rax
batches 52bfb8 emit.c:3035    vmovdqu64 ZMMWORD PTR [rsp+0x80],zmm4
batches 52bfc0 emit.c:3035    vmovdqu64 ZMMWORD PTR [rsp+0x100],zmm2
batches 52bfc8 emit.c:3035    vmovdqu64 ZMMWORD PTR [rsp+0xc0],zmm3
batches 52bfd0 emit.c:3035    jmp 52bff1 <wf_ke_ops+0xd1>
batches 52bfd2 emit.c:3035    data16 data16 data16 data16 cs nop WORD PTR [rax+rax*1+0x0]
batches 52bfe0 emit.c:87      mov QWORD PTR [r13+0x0],0x6b6b3e
batches 52bfe8 emit.c:3035    cmp ebx,r11d
batches 52bfeb emit.c:3035    jae 535462 <wf_ke_ops+0x9542>
batches 52bff1 emit.c:3035    cmp QWORD PTR [r13+0x0],0x0
batches 52bff6 emit.c:3035    jne 535462 <wf_ke_ops+0x9542>
batches 52bffc emit.c:3045    mov eax,DWORD PTR [r12]
batches 52c000 emit.c:3045    lea ecx,[rax+0x4]
batches 52c003 emit.c:3045    cmp ecx,DWORD PTR [r15]
batches 52c006 emit.c:3045    ja 52bfe0 <wf_ke_ops+0xc0>
batches 52c008 emit.c:3037    mov ecx,r11d
batches 52c00b emit.c:3037    sub ecx,ebx
batches 52c00d emit.c:3039    mov edx,ebx
batches 52c00f emit.c:3039    shl rdx,0x4
batches 52c013 emit.c:3037    mov esi,0x4
batches 52c018 emit.c:3038    mov edi,0xffffffff
batches 52c01d emit.c:3040    vmovdqa64 zmm1,zmm2
batches 52c023 emit.c:3037    cmp ecx,0x4
batches 52c026 emit.c:3037    cmovae ecx,esi
batches 52c029 emit.c:3038    lea esi,[rcx+rcx*1]
batches 52c02c emit.c:3038    shlx esi,edi,esi
batches 52c031 emit.c:3038    not sil
batches 52c034 emit.c:3039    kmovd k1,esi
batches 52c038 emit.c:3042    lea esi,[rcx*4+0x0]
batches 52c03f emit.c:3039    vmovdqu64 zmm0{k1}{z},ZMMWORD PTR [r8+rdx*1]
batches 52c046 emit.c:3040    vpermt2b zmm1,zmm0,zmm3
batches 52c04c emit.c:3043    vptestmd k0,zmm0,zmm5
batches 52c052 emit.c:3043    kmovd edx,k0
batches 52c056 emit.c:3043    and edx,0x1111
batches 52c05c emit.c:3041    vptestmd k0,zmm1,zmm6
batches 52c062 emit.c:3041    kmovd edi,k0
batches 52c066 emit.c:3041    bzhi esi,edi,esi
batches 52c06b emit.c:3041    and esi,0x1111
batches 52c071 emit.c:3044    xor r14d,r14d
batches 52c074 emit.c:3044    tzcnt r14d,esi
batches 52c079 emit.c:3044    shr r14d,0x2
batches 52c07d emit.c:3044    test esi,esi
batches 52c07f emit.c:3044    cmove r14d,ecx
batches 52c083 emit.c:3051    mov rcx,QWORD PTR [r9]
batches 52c086 emit.c:3051    shl edx,0x2
batches 52c089 emit.c:3051    shl rax,0x4
batches 52c08d emit.c:3051    kmovd k1,edx
batches 52c091 emit.c:3051    vpaddd zmm0{k1},zmm0,zmm4
batches 52c097 emit.c:3051    vmovdqu64 ZMMWORD PTR [rcx+rax*1],zmm0
batches 52c09e emit.c:3051    mov ecx,DWORD PTR [r12]
batches 52c0a2 emit.c:3052    add ecx,r14d
batches 52c0a5 emit.c:3053    add r14d,ebx
batches 52c0a8 emit.c:3052    mov DWORD PTR [r12],ecx
batches 52c0ac emit.c:3044    test esi,esi
batches 52c0ae emit.c:3054    je 52c161 <wf_ke_ops+0x241>
batches 535462 emit.c:87      add rsp,0x318
batches 535469 emit.c:87      pop rbx
batches 53546a emit.c:87      pop r12
batches 53546c emit.c:87      pop r13
batches 53546e emit.c:87      pop r14
batches 535470 emit.c:87      pop r15
batches 535472 emit.c:87      pop rbp
batches 535473 emit.c:3057    vzeroupper
batches 535476 emit.c:3057    ret
