// Moves everything linked after it by PAD bytes: the kernels' .text sections are aligned to 16, and this one ends PAD past 64.
    .section .text.s0pad, "ax", @progbits
    .p2align 6
    .skip 64 + PAD, 0x90
    .section .note.GNU-stack, "", @progbits
