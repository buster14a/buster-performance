// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Supplemental execution evidence for F1. No signals, faults or changes to cr_int.
// The tested prologue reaches 64 bytes below the aligned pre-call pointer.
// Its 128-byte SysV red zone ends 192 bytes below that same pointer.
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static _Alignas(64) unsigned char storage[65536];
int c2_call(unsigned char* base);

__asm__(".text\n"
        ".globl c2_call\n"
        ".type c2_call,@function\n"
        "c2_call:\n"
        "push %r12\n"
        "mov %rsp,%r12\n"
        "lea 65536(%rdi),%rsp\n"
        "mov $3,%edi\n"
        "call cr_int\n"
        "mov %r12,%rsp\n"
        "pop %r12\n"
        "ret\n"
        ".size c2_call,.-c2_call\n");

int main(void)
{
    memset(storage, 0xa5, sizeof(storage));
    const int value = c2_call(storage);
    size_t deepest = 0u, outside = 0u;
    for (size_t depth = 1u; depth <= sizeof(storage); depth += 1u)
    {
        if (storage[sizeof(storage) - depth] != 0xa5u)
        {
            deepest = depth;
            outside += depth > 192u;
        }
    }
    unsigned word;
    memcpy(&word, storage + sizeof(storage) - 400u, sizeof(word));
    printf("cr_int(3)=%d deepest_change=%zu changed_beyond_192=%zu word_at_400=%08x\n", value, deepest, outside, word);
    return value != 10 || deepest == 0u ? 2 : outside != 0u;
}
