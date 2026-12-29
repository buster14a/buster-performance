// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* Independent C17/LP64 checks for integer promotions and usual arithmetic conversions. */
#if BUSTER_CASE == 1
int main(void)
{
    _Bool b = 1;
    signed char sc = -1;
    unsigned char uc = 255;
    unsigned short us = 65535;
    return !(_Generic(+b, int: 1, default: 0) && _Generic(+sc, int: 1, default: 0) &&
             _Generic(+uc, int: 1, default: 0) && _Generic(+us, int: 1, default: 0) &&
             uc + 1 == 256 && us + 1 == 65536);
}
#elif BUSTER_CASE == 2
int main(void)
{
    int si = -1;
    unsigned int ui = 1;
    unsigned int wrapped = 0u - 1u;
    return !(_Generic(si + ui, unsigned int: 1, default: 0) &&
             si + ui == 0u && wrapped == 4294967295u && ~wrapped == 0u);
}
#elif BUSTER_CASE == 3
int main(void)
{
    long sl = -1L;
    unsigned long ul = 1UL;
    unsigned long wrapped = 0UL - 1UL;
    return !(_Generic(sl + ul, unsigned long: 1, default: 0) &&
             sl + ul == 0UL && wrapped == 18446744073709551615UL && ~wrapped == 0UL);
}
#elif BUSTER_CASE == 4
int main(void)
{
    long long sll = -1LL;
    unsigned long long ull = 1ULL;
    unsigned long long wrapped = 0ULL - 1ULL;
    return !(_Generic(sll + ull, unsigned long long: 1, default: 0) &&
             sll + ull == 0ULL && wrapped == 18446744073709551615ULL && ~wrapped == 0ULL);
}
#elif BUSTER_CASE == 5
int main(void)
{
    unsigned int ui = 4294967295u;
    long sl = -1L;
    long sum = ui + sl;
    return !(_Generic(ui + sl, long: 1, default: 0) &&
             sum == 4294967294L && -1L + 1U == 0L && ui + 1L == 4294967296L);
}
#elif BUSTER_CASE == 6
int main(void)
{
    unsigned int ui = 4294967295u;
    long long sll = -1LL;
    long long sum = ui + sll;
    return !(_Generic(ui + sll, long long: 1, default: 0) &&
             sum == 4294967294LL && -1LL + 1U == 0LL && ui + 1LL == 4294967296LL);
}
#elif BUSTER_CASE == 7
int main(void)
{
    unsigned long ul = 1UL;
    long long sll = -1LL;
    unsigned long long sum = ul + sll;
    return !(_Generic(ul + sll, unsigned long long: 1, default: 0) &&
             sum == 0ULL && sll + ul == 0ULL && ul + 0LL == 1ULL);
}
#elif BUSTER_CASE == 8
int main(void)
{
    return !(_Generic(2147483647, int: 1, default: 0) &&
             _Generic(2147483648, long: 1, default: 0) &&
             _Generic(9223372036854775807, long: 1, default: 0));
}
#elif BUSTER_CASE == 9
int main(void)
{
    return !(_Generic(0x7fffffff, int: 1, default: 0) &&
             _Generic(0x80000000, unsigned int: 1, default: 0) &&
             _Generic(0xffffffff, unsigned int: 1, default: 0) &&
             _Generic(0xffffffffffffffff, unsigned long: 1, default: 0));
}
#elif BUSTER_CASE == 10
int main(void)
{
    return !(_Generic(1U, unsigned int: 1, default: 0) &&
             _Generic(1L, long: 1, default: 0) &&
             _Generic(1UL, unsigned long: 1, default: 0) &&
             _Generic(1LL, long long: 1, default: 0) &&
             _Generic(1ULL, unsigned long long: 1, default: 0));
}
#elif BUSTER_CASE == 11
int main(void)
{
    unsigned long n = sizeof(int);
    return !(_Generic(sizeof(int), unsigned long: 1, default: 0) &&
             _Generic(sizeof(int) + 0, unsigned long: 1, default: 0) &&
             _Generic(sizeof(int) < 1UL, int: 1, default: 0) &&
             n == 4UL && sizeof(int) == 4UL);
}
#elif BUSTER_CASE == 12
int main(void)
{
    int c = 'A';
    return !(_Generic('A', int: 1, default: 0) &&
             _Generic('A' + 0U, unsigned int: 1, default: 0) &&
             _Generic(c + 0, int: 1, default: 0) &&
             c == 'A' && 'A' - 'A' == 0);
}
#elif BUSTER_CASE == 13
int main(void)
{
    unsigned char uc = 0;
    unsigned short us = 0;
    return !(_Generic(~uc, int: 1, default: 0) &&
             _Generic(~us, int: 1, default: 0) &&
             _Generic(~0U, unsigned int: 1, default: 0) &&
             _Generic(~0UL, unsigned long: 1, default: 0) &&
             ~uc == -1 && ~us == -1 && ~0U == 4294967295u);
}
#elif BUSTER_CASE == 14
int main(void)
{
    unsigned char uc = 1;
    unsigned short us = 1;
    return !(_Generic(uc << 1, int: 1, default: 0) &&
             _Generic(us << 1, int: 1, default: 0) &&
             _Generic(1U << 1, unsigned int: 1, default: 0) &&
             _Generic(1L << 1, long: 1, default: 0) &&
             uc << 1 == 2 && us << 1 == 2 && 1U << 1 == 2u && 1L << 1 == 2L);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile int cond = 1;
    unsigned int u = cond ? -1 : 0U;
    long l = cond ? 1L : 0U;
    return !(_Generic(cond ? -1 : 0U, unsigned int: 1, default: 0) &&
             _Generic(cond ? 1L : 0U, long: 1, default: 0) &&
             u == 4294967295u && l == 1L);
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile unsigned char uc = 250;
    volatile signed char sc = -7;
    volatile unsigned int ui = 4294967295u;
    volatile int si = 2;
    return !(_Generic(uc + sc, int: 1, default: 0) && uc + sc == 243 &&
             _Generic(ui + si, unsigned int: 1, default: 0) && ui + si == 1u);
}
#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
