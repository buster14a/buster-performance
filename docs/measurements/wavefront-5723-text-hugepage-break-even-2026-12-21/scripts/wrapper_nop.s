    .section .text.zzask,"ax",@progbits
    .globl wf_ask_entry
    .type wf_ask_entry,@function
wf_ask_entry:
    movl $0x400000, %edi
    movl $0x200000, %esi
    movl $25, %edx
    movl $28, %eax
    .byte 0x66,0x90
    jmp wf_cc_start
    .size wf_ask_entry, .-wf_ask_entry
    .section .note.GNU-stack,"",@progbits
