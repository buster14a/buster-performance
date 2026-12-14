// The padding scheme of tools/wavefront/wf_kernels.c (fc0c4bf72, lines 44-52) on a file small
// enough to read: does the pad move the functions?
#include <stdio.h>

#ifndef WFK_PAD_BYTES
#define WFK_PAD_BYTES 0
#endif
#define PAD_STR_I(x) #x
#define PAD_STR(x) PAD_STR_I(x)

#if WFK_PAD_BYTES > 0
__asm__(
    ".section .text.wfk_pad,\"ax\",@progbits\n"
    ".globl wfk_text_pad\n"
    "wfk_text_pad:\n"
    ".space " PAD_STR(WFK_PAD_BYTES) ", 0x90\n"
    ".previous\n"
);
#endif

__attribute__((noinline)) int wfk_pass_a(int x)
{
    return x * 3 + 1;
}

__attribute__((noinline)) int wfk_pass_b(int x)
{
    return x ^ (x >> 3);
}

int main(int argc, char** argv)
{
    (void)argv;
    printf("%d\n", wfk_pass_a(argc) + wfk_pass_b(argc));
    return 0;
}
