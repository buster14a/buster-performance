/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* C90 arithmetic differential controls for #6739, selected by -DBUSTER_CASE=N. */
/* Cases 1-5: division/remainder; 6-7: integral promotions; 8-10: usual conversions;
   11-12: unsigned wraparound; 13-14: bitwise operations; 15-16: short circuit. */

#if BUSTER_CASE == 1
int main(void)
{
    int dividend = 100;
    int divisor = 7;
    int result = (dividend / divisor == 14) && (dividend % divisor == 2);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    long dividend = 9223372036854775807L;
    long divisor = 10L;
    int result = (dividend / divisor == 922337203685477580L) && (dividend % divisor == 7L);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    unsigned int dividend = ~0u;
    int result = (dividend / 10u == 429496729u) && (dividend % 10u == 5u);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    unsigned long dividend = ~0UL;
    int result = (dividend / 10UL == 1844674407370955161UL) && (dividend % 10UL == 5UL);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int six = 6;
    int seven = 7;
    int result = (six / seven == 0) && (six % seven == 6) && (seven / seven == 1)
        && (seven % seven == 0) && (0 / 1 == 0) && (0 % 1 == 0);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    unsigned short dividend = 65535;
    int result = (dividend / 2 == 32767) && (dividend % 2 == 1)
        && (dividend - 65536 < 0) && (sizeof(dividend / 2) == sizeof(int));
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    unsigned char u = 250;
    signed char s = 100;
    signed char neg = -5;
    int result = (u / 7 == 35) && (u % 7 == 5) && (s / 7 == 14) && (s % 7 == 2)
        && (u - 256 < 0) && (neg < 0)
        && (sizeof(u / 7) == sizeof(int)) && (sizeof(s / 7) == sizeof(int));
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int signed_value = -1;
    unsigned int unsigned_value = 1u;
    int result = !(signed_value < unsigned_value) && (signed_value > unsigned_value)
        && (signed_value + unsigned_value == 0u);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    unsigned int a = 4000000000u;
    long b = -5000000000L;
    int result = (a + b == -1000000000L) && (a + b < 0L)
        && (sizeof(a + b) == sizeof(long));
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int a = -1;
    unsigned long b = 0UL;
    int result = (a + b == ~0UL) && !(a < b) && (sizeof(a + b) == sizeof(unsigned long));
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned int maximum = ~0u;
    int result = (maximum + 1u == 0u) && (0u - 1u == maximum) && (maximum * 2u == ~1u);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    unsigned long maximum = ~0UL;
    int result = (maximum + 1UL == 0UL) && (0UL - 1UL == maximum)
        && (maximum * 2UL == ~1UL);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned int a = 0xF0F0F0F0u;
    unsigned int b = 0x0F0F0F0Fu;
    int result = ((a & b) == 0u) && ((a | b) == ~0u) && ((a ^ b) == ~0u) && (~a == b);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned char c = 0x80u;
    int result = ((c ^ 0xffu) == 0x7fu) && ((c | 0x100u) == 0x180u)
        && ((c & 0x80u) == 0x80u) && (sizeof(c ^ 0xffu) == sizeof(unsigned int));
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int zero = 0;
    int one = 1;
    int side = 0;
    int result = ((zero && (side = 1)) == 0) && (side == 0)
        && ((one || (side = 2)) == 1) && (side == 0);
    return result ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int zero = 0;
    int one = 1;
    int side = 0;
    int result = ((one && (side = 3)) == 1) && (side == 3)
        && ((zero || (side = 7)) == 1) && (side == 7) && ((!zero) == 1)
        && ((!one) == 0) && (sizeof(one && side) == sizeof(int));
    return result ? 0 : 1;
}
#else
#error BUSTER_CASE must select a case from 1 to 16
#endif
