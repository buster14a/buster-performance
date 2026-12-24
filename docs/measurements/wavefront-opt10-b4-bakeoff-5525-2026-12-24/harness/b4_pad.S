/* Placement shift object for 4-placement (0, 16, 32, 48 B) B4 binaries */
.text
.global b4_placement_pad
b4_placement_pad:
.rept B4_PAD_BYTES
    .byte 0x90
.endr
.section .note.GNU-stack,"",@progbits
