# Padding that makes the program's read-only-and-executable segment at least 2 MiB long (buster#5673).
    .section .rodata.zzpad,"a",@progbits
    .skip 0x48000
    .section .note.GNU-stack,"",@progbits
