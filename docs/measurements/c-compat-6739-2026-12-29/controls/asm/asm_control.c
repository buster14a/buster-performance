// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// Self-checking GNU inline-asm arithmetic cases for the external matrix
// (#6739). Build one program with -DBUSTER_CASE=1..12. Each case is valid C17
// and GNU17 with __asm__, uses Linux x86-64 AT&T integer-register templates
// containing only add, sub, mov, lea, or an empty template, and never accesses
// memory or environment state from asm. main returns 0 when its observable
// matches and nonzero otherwise.

#include <stdint.h>

#if !defined(BUSTER_CASE) || (BUSTER_CASE < 1) || (BUSTER_CASE > 12)
#error "BUSTER_CASE must be defined to 1..12"
#elif BUSTER_CASE == 1
// Observable: value becomes 0x00000020, the low 32 bits of 0xfffffff0 + 0x30.
// Tests a "+r" read-write operand, 32-bit add, and the "cc" clobber.
int main(void)
{
    uint32_t value = UINT32_C(0xfffffff0);
    uint32_t addend = UINT32_C(0x00000030);
    int status;

    __asm__("addl %1, %0" : "+r"(value) : "r"(addend) : "cc");
    status = value != UINT32_C(0x00000020);
    return status;
}
#elif BUSTER_CASE == 2
// Observable: value becomes 0xfffffffffffffffe, 5 - 7 modulo 2^64.
// Tests a "+r" read-write operand, 64-bit sub, and the "cc" clobber.
int main(void)
{
    uint64_t value = UINT64_C(0x0000000000000005);
    uint64_t subtrahend = UINT64_C(0x0000000000000007);
    int status;

    __asm__("subq %1, %0" : "+r"(value) : "r"(subtrahend) : "cc");
    status = value != UINT64_C(0xfffffffffffffffe);
    return status;
}
#elif BUSTER_CASE == 3
// Observable: result becomes 0x00000003, the low 32 bits of 0xfffffffe + 5.
// Tests tied input "0": the add reads and writes the same register supplied
// for the output operand before updating it in place.
int main(void)
{
    uint32_t incoming = UINT32_C(0xfffffffe);
    uint32_t addend = UINT32_C(0x00000005);
    uint32_t result = UINT32_C(0);
    int status;

    __asm__("addl %2, %0" : "=r"(result) : "0"(incoming), "r"(addend) : "cc");
    status = result != UINT32_C(0x00000003);
    return status;
}
#elif BUSTER_CASE == 4
// Observable: value becomes 0x11131517191b1d1f, the exact 64-bit sum.
// Tests named operands [lhs] and [rhs] in a plus constraint and 64-bit add.
int main(void)
{
    uint64_t value = UINT64_C(0x0102030405060708);
    uint64_t addend = UINT64_C(0x1011121314151617);
    int status;

    __asm__("addq %[rhs], %[lhs]" : [lhs] "+r"(value) : [rhs] "r"(addend) : "cc");
    status = value != UINT64_C(0x11131517191b1d1f);
    return status;
}
#elif BUSTER_CASE == 5
// Observable: value becomes 0xffffffef, 0x10 - 0x21 modulo 2^32.
// Tests an "i" immediate input constraint on subtraction and the "cc" clobber.
int main(void)
{
    uint32_t value = UINT32_C(0x00000010);
    int status;

    __asm__("subl %1, %0" : "+r"(value) : "i"(UINT32_C(0x00000021)) : "cc");
    status = value != UINT32_C(0xffffffef);
    return status;
}
#elif BUSTER_CASE == 6
// Observable: result becomes 93, from writing 100 to the output before
// reading the input 7. Tests a direct AT&T immediate "$100", a multi-instruction
// template, and early clobber "=&r" so the output cannot share the input register.
int main(void)
{
    uint32_t input = UINT32_C(7);
    uint32_t result = UINT32_C(0);
    int status;

    __asm__("movl $100, %0\n\t"
            "subl %1, %0"
            : "=&r"(result)
            : "r"(input)
            : "cc");
    status = result != UINT32_C(93);
    return status;
}
#elif BUSTER_CASE == 7
// Observable: value remains 0xfedcba9876543210 after an empty volatile asm
// statement. Tests an empty template, volatile, "+r", and the "cc" clobber.
int main(void)
{
    uint64_t value = UINT64_C(0xfedcba9876543210);
    int status;

    __asm__ volatile("" : "+r"(value) : : "cc");
    status = value != UINT64_C(0xfedcba9876543210);
    return status;
}
#elif BUSTER_CASE == 8
// Observable: result becomes 0x0000000300000001, the low 64 bits of
// (0x100000002 + 0x200000004 - 5). Tests escaped "%%rax", newline escapes,
// explicit "rax" and "cc" clobbers, volatile, and a four-instruction template.
int main(void)
{
    uint64_t left = UINT64_C(0x0000000100000002);
    uint64_t right = UINT64_C(0x0000000200000004);
    uint64_t result = UINT64_C(0);
    int status;

    __asm__ volatile(
        "movq %1, %%rax\n\t"
        "addq %2, %%rax\n\t"
        "subq $5, %%rax\n\t"
        "movq %%rax, %0"
        : "=r"(result)
        : "r"(left), "r"(right)
        : "rax", "cc");
    status = result != UINT64_C(0x0000000300000001);
    return status;
}
#elif BUSTER_CASE == 9
// Observable: result becomes 0x0000000000010118, base + index*8 + 24.
// Tests "leaq" register arithmetic with a constant displacement and named
// operands; lea computes the address value without accessing memory.
int main(void)
{
    uint64_t base = UINT64_C(0x0000000000010000);
    uint64_t index = UINT64_C(0x0000000000000020);
    uint64_t result = UINT64_C(0);
    int status;

    __asm__("leaq 24(%[base],%[index],8), %[result]"
            : [result] "=r"(result)
            : [base] "r"(base), [index] "r"(index));
    status = result != UINT64_C(0x0000000000010118);
    return status;
}
#elif BUSTER_CASE == 10
// Observable: result becomes 0x12345679, the constant 0x12345678 moved to the
// output plus the immediate 1. Tests an "n" constant input constraint, movl,
// a direct AT&T "$1" immediate, and a multi-instruction template.
int main(void)
{
    uint32_t result = UINT32_C(0);
    int status;

    __asm__("movl %1, %0\n\t"
            "addl $1, %0"
            : "=r"(result)
            : "n"(UINT32_C(0x12345678))
            : "cc");
    status = result != UINT32_C(0x12345679);
    return status;
}
#elif BUSTER_CASE == 11
// Observable: result becomes 0x0000007f, 0x100 - 0x81.
// Tests a semicolon-separated movl then subl template, early clobber "=&r"
// keeping the output distinct from both inputs across the initial mov, and cc.
int main(void)
{
    uint32_t minuend = UINT32_C(0x00000100);
    uint32_t subtrahend = UINT32_C(0x00000081);
    uint32_t result = UINT32_C(0);
    int status;

    __asm__("movl %1, %0; subl %2, %0"
            : "=&r"(result)
            : "r"(minuend), "r"(subtrahend)
            : "cc");
    status = result != UINT32_C(0x0000007f);
    return status;
}
#elif BUSTER_CASE == 12
// Observable: result becomes 0x0123456789abcdef through an empty template.
// Tests empty asm with named output [out] and a constant input tied to it by
// the "0" matching constraint.
int main(void)
{
    uint64_t result = UINT64_C(0);
    int status;

    __asm__("" : [out] "=r"(result) : [in] "0"(UINT64_C(0x0123456789abcdef)));
    status = result != UINT64_C(0x0123456789abcdef);
    return status;
}
#endif
