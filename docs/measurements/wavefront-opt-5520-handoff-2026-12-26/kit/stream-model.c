// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Timing sketches for an ordered forward copy and constant fill in K-Emit. No compiler results use them.
#define TEXT(...) #__VA_ARGS__ "\n"
__asm__(
    ".text\n.intel_syntax noprefix\n.p2align 4\n"
    ".globl __wrap_k_copy_u8\n.type __wrap_k_copy_u8,@function\n__wrap_k_copy_u8:\n"
    TEXT(test rdx, rdx)
    TEXT(je .LretC)
    TEXT(mov rcx, rdx)
#if ARM != 3
    TEXT(mov rax, rdi)
    TEXT(sub rax, rsi)
    TEXT(cmp rax, 64)
    TEXT(jb .Lrep)
#if ARM >= 5
#if ARM == 6 || ARM == 8
    TEXT(sub rcx, 128)
    TEXT(jbe .Lctop)
    ".Lctwo:\n"
    TEXT(vmovdqu64 zmm16, [rsi])
#if ARM == 8
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(vmovdqu64 zmm17, [rsi+64])
    TEXT(vmovdqu64 [rdi+64], zmm17)
    TEXT(add rdi, 128)
#else
    TEXT(vmovdqu64 [rsi+rax], zmm16)
    TEXT(vmovdqu64 zmm17, [rsi+64])
    TEXT(vmovdqu64 [rsi+rax+64], zmm17)
#endif
    TEXT(add rsi, 128)
    TEXT(sub rcx, 128)
    TEXT(ja .Lctwo)
    ".Lctop:\n"
    TEXT(add rcx, 128)
#endif
    TEXT(sub rcx, 64)
    TEXT(jbe .Lctail)
    ".Lcline:\n"
    TEXT(vmovdqu64 zmm16, [rsi])
#if ARM == 7 || ARM == 8
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rdi, 64)
#else
    TEXT(vmovdqu64 [rsi+rax], zmm16)
#endif
    TEXT(add rsi, 64)
    TEXT(sub rcx, 64)
    TEXT(ja .Lcline)
    ".Lctail:\n"
    TEXT(add rcx, 64)
#if ARM == 5 || ARM == 6
    TEXT(lea rdi, [rsi+rax])
#endif
#elif ARM == 1
    TEXT(cmp rcx, 64)
    TEXT(jbe .Lctail)
    ".Lcline:\n"
    TEXT(vmovdqu64 zmm16, [rsi])
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rsi, 64)
    TEXT(add rdi, 64)
    TEXT(sub rcx, 64)
    TEXT(cmp rcx, 64)
    TEXT(ja .Lcline)
#elif ARM == 4
    TEXT(cmp rcx, 1024)
    TEXT(ja .Lrep)
    TEXT(cmp rcx, 64)
    TEXT(jbe .Lctail)
    ".Lcline:\n"
    TEXT(vmovdqu64 zmm16, [rsi])
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rsi, 64)
    TEXT(add rdi, 64)
    TEXT(sub rcx, 64)
    TEXT(cmp rcx, 64)
    TEXT(ja .Lcline)
#else
    TEXT(cmp rcx, 64)
    TEXT(ja .Lrep)
#endif
#if ARM < 5
    ".Lctail:\n"
#endif
    TEXT(mov rax, -1)
    TEXT(bzhi rax, rax, rcx)
    TEXT(kmovq k1, rax)
    TEXT(vmovdqu8 zmm16{k1}{z}, [rsi])
    TEXT(vmovdqu8 [rdi]{k1}, zmm16)
    TEXT(ret)
#else
    TEXT(cmp rcx, 8)
    TEXT(jae .Lrep)
    TEXT(xor edx, edx)
    ".Lcsmall:\n"
    TEXT(movzx eax, byte ptr [rsi + rdx])
    TEXT(mov byte ptr [rdi + rdx], al)
    TEXT(inc rdx)
    TEXT(cmp rdx, rcx)
    TEXT(jb .Lcsmall)
    TEXT(ret)
#endif
    ".Lrep:\n"
    TEXT(rep movsb)
    ".LretC:\n"
    TEXT(ret)
    ".size __wrap_k_copy_u8,.-__wrap_k_copy_u8\n.p2align 4\n"
    ".globl __wrap_k_fill_u32\n.type __wrap_k_fill_u32,@function\n__wrap_k_fill_u32:\n"
    TEXT(test rdx, rdx)
    TEXT(je .LretF)
    TEXT(mov rcx, rdx)
    TEXT(mov eax, esi)
#if ARM == 3
    TEXT(cmp rcx, 8)
    TEXT(jae .Lstos)
    TEXT(xor edx, edx)
    ".Lfsmall:\n"
    TEXT(mov dword ptr [rdi+4*rdx], eax)
    TEXT(inc rdx)
    TEXT(cmp rdx, rcx)
    TEXT(jb .Lfsmall)
    TEXT(ret)
    ".Lstos:\n"
    TEXT(rep stosd)
#else
    TEXT(vpbroadcastd zmm16, eax)
#if ARM == 2
    TEXT(cmp rcx, 64)
    TEXT(jb .Lflines)
    ".Lfchunk:\n"
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(vmovdqu64 [rdi+64], zmm16)
    TEXT(vmovdqu64 [rdi+128], zmm16)
    TEXT(vmovdqu64 [rdi+192], zmm16)
    TEXT(add rdi, 256)
    TEXT(sub rcx, 64)
    TEXT(cmp rcx, 64)
    TEXT(jae .Lfchunk)
    ".Lflines:\n"
#endif
#if ARM >= 5
#if ARM >= 6
    TEXT(sub rcx, 32)
    TEXT(jbe .Lftop)
    ".Lftwo:\n"
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(vmovdqu64 [rdi+64], zmm16)
    TEXT(add rdi, 128)
    TEXT(sub rcx, 32)
    TEXT(ja .Lftwo)
    ".Lftop:\n"
    TEXT(add rcx, 32)
#endif
    TEXT(sub rcx, 16)
    TEXT(jbe .Lfdone)
    ".Lfline:\n"
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rdi, 64)
    TEXT(sub rcx, 16)
    TEXT(ja .Lfline)
    ".Lfdone:\n"
    TEXT(add rcx, 16)
#elif ARM == 4
    TEXT(cmp rcx, 16)
    TEXT(jb .Lftail)
    TEXT(lea rdx, [rdi+rcx*4-64])
    ".Lfstride:\n"
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rdi, 64)
    TEXT(cmp rdi, rdx)
    TEXT(jb .Lfstride)
    TEXT(vmovdqu64 [rdx], zmm16)
    TEXT(ret)
#else
    TEXT(cmp rcx, 16)
    TEXT(jbe .Lftail)
    ".Lfline:\n"
    TEXT(vmovdqu64 [rdi], zmm16)
    TEXT(add rdi, 64)
    TEXT(sub rcx, 16)
    TEXT(cmp rcx, 16)
    TEXT(ja .Lfline)
#endif
    ".Lftail:\n"
    TEXT(mov edx, -1)
    TEXT(bzhi edx, edx, ecx)
    TEXT(kmovw k1, edx)
    TEXT(vmovdqu32 [rdi]{k1}, zmm16)
#endif
    ".LretF:\n"
    TEXT(ret)
    ".size __wrap_k_fill_u32,.-__wrap_k_fill_u32\n.att_syntax prefix\n");
