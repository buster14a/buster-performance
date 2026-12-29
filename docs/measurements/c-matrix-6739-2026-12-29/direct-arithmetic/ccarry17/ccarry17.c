// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU C17 carry/borrow builtin controls (#6899): select one with -DBUSTER_CASE=1..16.
// Each main returns 0 only if that example's results and carry/borrow outputs are correct.
#if BUSTER_CASE == 1
int main(void)
{
    unsigned int carry = 99u;
    unsigned int sum = __builtin_addc(0x12345678u, 0x11111111u, 0u, &carry);
    _Static_assert(sizeof(unsigned int) == 4u, "LP64 unsigned int");
    return sum != 0x23456789u || carry != 0u;
}
#elif BUSTER_CASE == 2
int main(void)
{
    unsigned int carry = 3u;
    unsigned int sum = __builtin_addc(0xffffffffu, 1u, 0u, &carry);
    return sum != 0u || carry != 1u;
}
#elif BUSTER_CASE == 3
int main(void)
{
    unsigned int carry = 7u, lo, mid, hi;
    lo = __builtin_addc(0xffffffffu, 1u, 0u, &carry);
    mid = __builtin_addc(0xffffffffu, 0u, carry, &carry);
    hi = __builtin_addc(1u, 2u, carry, &carry);
    return lo != 0u || mid != 0u || hi != 4u || carry != 0u;
}
#elif BUSTER_CASE == 4
int main(void)
{
    unsigned int carry = 5u;
    unsigned int sum = __builtin_addc(0xfffffff0u, 0x0fu, 2u, &carry);
    return sum != 1u || carry != 1u;
}
#elif BUSTER_CASE == 5
int main(void)
{
    unsigned int buf[2] = {42u, 43u}, i = 0u;
    unsigned int sum = __builtin_addc(0xffffffffu, 0u, 1u, &buf[i++]);
    return sum != 0u || i != 1u || buf[0] != 1u || buf[1] != 43u;
}
#elif BUSTER_CASE == 6
int main(void)
{
    unsigned long carry = 9ul;
    unsigned long sum = __builtin_addcl(0x0000000100000000ul, 0x0000000200000000ul, 1ul, &carry);
    _Static_assert(sizeof(unsigned long) == 8u, "LP64 unsigned long");
    return sum != 0x0000000300000001ul || carry != 0ul || _Generic(__builtin_addcl(0ul, 0ul, 0ul, &carry), unsigned long: 0, default: 1);
}
#elif BUSTER_CASE == 7
int main(void)
{
    unsigned long carry = 4ul;
    unsigned long sum = __builtin_addcl(0xfffffffffffffffful, 1ul, 0ul, &carry);
    return sum != 0ul || carry != 1ul;
}
#elif BUSTER_CASE == 8
int main(void)
{
    unsigned long carry = 0ul, lo, hi;
    lo = __builtin_addcl(0xfffffffffffffffful, 1ul, 0ul, &carry);
    hi = __builtin_addcl(0xfffffffffffffffful, 0ul, carry, &carry);
    return lo != 0ul || hi != 0ul || carry != 1ul;
}
#elif BUSTER_CASE == 9
int main(void)
{
    unsigned long long carry = 8ull;
    unsigned long long sum = __builtin_addcll(0x0000000100000000ull, 0x0000000200000000ull, 1ull, &carry);
    _Static_assert(sizeof(unsigned long long) == 8u, "LP64 unsigned long long");
    return sum != 0x0000000300000001ull || carry != 0ull || _Generic(__builtin_addcll(0ull, 0ull, 0ull, &carry), unsigned long long: 0, default: 1);
}
#elif BUSTER_CASE == 10
int main(void)
{
    unsigned long long carry = 0ull;
    unsigned long long sum = __builtin_addcll(0xffffffffffffffffull, 0xffffffffffffffffull, 1ull, &carry);
    return sum != 0xffffffffffffffffull || carry != 1ull;
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned long long carry = 0ull, lo, mid, hi;
    lo = __builtin_addcll(0xffffffffffffffffull, 1ull, 0ull, &carry);
    mid = __builtin_addcll(0xffffffffffffffffull, 0ull, carry, &carry);
    hi = __builtin_addcll(0xffffffffffffffffull, 0ull, carry, &carry);
    return lo != 0ull || mid != 0ull || hi != 0ull || carry != 1ull;
}
#elif BUSTER_CASE == 12
int main(void)
{
    unsigned int borrow = 99u;
    unsigned int diff = __builtin_subc(0x12345678u, 0x11111111u, 0u, &borrow);
    return diff != 0x01234567u || borrow != 0u;
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned int borrow = 0u;
    unsigned int diff = __builtin_subc(0u, 0u, 1u, &borrow);
    return diff != 0xffffffffu || borrow != 1u;
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned int borrow = 0u, lo, hi;
    lo = __builtin_subc(0u, 1u, 0u, &borrow);
    hi = __builtin_subc(1u, 0u, borrow, &borrow);
    return lo != 0xffffffffu || hi != 0u || borrow != 0u;
}
#elif BUSTER_CASE == 15
int main(void)
{
    unsigned long b1 = 7ul, b2 = 7ul;
    unsigned long d1 = __builtin_subcl(0x0000000500000000ul, 0x0000000200000000ul, 0ul, &b1);
    unsigned long d2 = __builtin_subcl(0ul, 1ul, 0ul, &b2);
    _Static_assert(sizeof(unsigned long) == 8u, "LP64 unsigned long");
    return d1 != 0x0000000300000000ul || b1 != 0ul || d2 != 0xfffffffffffffffful || b2 != 1ul || _Generic(__builtin_subcl(0ul, 0ul, 0ul, &b1), unsigned long: 0, default: 1);
}
#elif BUSTER_CASE == 16
int main(void)
{
    unsigned long long b1 = 7ull, b2 = 7ull;
    unsigned long long d1 = __builtin_subcll(0x0000000500000000ull, 0x0000000200000000ull, 0ull, &b1);
    unsigned long long d2 = __builtin_subcll(0ull, 0ull, 1ull, &b2);
    _Static_assert(sizeof(unsigned long long) == 8u, "LP64 unsigned long long");
    return d1 != 0x0000000300000000ull || b1 != 0ull || d2 != 0xffffffffffffffffull || b2 != 1ull || _Generic(__builtin_subcll(0ull, 0ull, 0ull, &b1), unsigned long long: 0, default: 1);
}
#else
#error "BUSTER_CASE must select 1..16"
#endif
