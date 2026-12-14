// A padding object to link first: its .text precedes every later object's.
#ifndef FIRST_PAD_BYTES
#define FIRST_PAD_BYTES 0
#endif
#define PAD_STR_I(x) #x
#define PAD_STR(x) PAD_STR_I(x)
__asm__(
    ".text\n"
    ".globl first_text_pad\n"
    "first_text_pad:\n"
    ".space " PAD_STR(FIRST_PAD_BYTES) ", 0x90\n"
);
