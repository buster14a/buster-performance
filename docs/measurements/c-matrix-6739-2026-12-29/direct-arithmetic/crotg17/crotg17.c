// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Differential controls for __builtin_stdc_rotate_left/right (#6901): select
// one independent case with -DBUSTER_CASE=1..16. Widths assume Linux LP64.

#if BUSTER_CASE == 1
int main(void)
{
    return _Generic(__builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)1), unsigned char: 0, default: 1)
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)0) != 0x97
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)1) != 0x2F
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)7) != 0xCB
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)8) != 0x97
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)9) != 0x2F
        || __builtin_stdc_rotate_left((unsigned char)0x97, (unsigned char)16) != 0x97;
}
#elif BUSTER_CASE == 2
int main(void)
{
    return _Generic(__builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)1), unsigned char: 0, default: 1)
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)0) != 0x97
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)1) != 0xCB
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)7) != 0x2F
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)8) != 0x97
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)9) != 0xCB
        || __builtin_stdc_rotate_right((unsigned char)0x97, (unsigned char)16) != 0x97;
}
#elif BUSTER_CASE == 3
int main(void)
{
    return _Generic(__builtin_stdc_rotate_left((unsigned short)0x1235, (short)1), unsigned short: 0, default: 1)
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)0) != 0x1235U
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)1) != 0x246AU
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)15) != 0x891AU
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)16) != 0x1235U
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)17) != 0x246AU
        || (unsigned short)__builtin_stdc_rotate_left((unsigned short)0x1235, (short)32) != 0x1235U;
}
#elif BUSTER_CASE == 4
int main(void)
{
    return _Generic(__builtin_stdc_rotate_right((unsigned short)0x1235, (short)1), unsigned short: 0, default: 1)
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)0) != 0x1235U
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)1) != 0x891AU
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)15) != 0x246AU
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)16) != 0x1235U
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)17) != 0x891AU
        || (unsigned short)__builtin_stdc_rotate_right((unsigned short)0x1235, (short)32) != 0x1235U;
}
#elif BUSTER_CASE == 5
int main(void)
{
    return _Generic(__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)1), unsigned int: 0, default: 1)
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)0) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)1) != 0x2468ACF2U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)31) != 0x891A2B3CU
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)32) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)33) != 0x2468ACF2U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, (int)64) != 0x12345679U;
}
#elif BUSTER_CASE == 6
int main(void)
{
    return _Generic(__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)1), unsigned int: 0, default: 1)
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)0) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)1) != 0x891A2B3CU
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)31) != 0x2468ACF2U
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)32) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)33) != 0x891A2B3CU
        || (unsigned int)__builtin_stdc_rotate_right((unsigned int)0x12345679, (int)64) != 0x12345679U;
}
#elif BUSTER_CASE == 7
int main(void)
{
    return _Generic(__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)1), unsigned long: 0, default: 1)
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)0) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)1) != 0x02468ACF13579BDEUL
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)63) != 0x8091A2B3C4D5E6F7UL
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)64) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)65) != 0x02468ACF13579BDEUL
        || (unsigned long)__builtin_stdc_rotate_left((unsigned long)0x0123456789ABCDEFL, (long)128) != 0x0123456789ABCDEFUL;
}
#elif BUSTER_CASE == 8
int main(void)
{
    return _Generic(__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)1), unsigned long: 0, default: 1)
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)0) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)1) != 0x8091A2B3C4D5E6F7UL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)63) != 0x02468ACF13579BDEUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)64) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)65) != 0x8091A2B3C4D5E6F7UL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, (long)128) != 0x0123456789ABCDEFUL;
}
#elif BUSTER_CASE == 9
int main(void)
{
    return _Generic(__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)1), unsigned long long: 0, default: 1)
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)0) != 0x0123456789ABCDEFULL
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)1) != 0x02468ACF13579BDEULL
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)63) != 0x8091A2B3C4D5E6F7ULL
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)64) != 0x0123456789ABCDEFULL
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)65) != 0x02468ACF13579BDEULL
        || (unsigned long long)__builtin_stdc_rotate_left((unsigned long long)0x0123456789ABCDEFLL, (long long)128) != 0x0123456789ABCDEFULL;
}
#elif BUSTER_CASE == 10
int main(void)
{
    return _Generic(__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)1), unsigned long long: 0, default: 1)
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)0) != 0x0123456789ABCDEFULL
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)1) != 0x8091A2B3C4D5E6F7ULL
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)63) != 0x02468ACF13579BDEULL
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)64) != 0x0123456789ABCDEFULL
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)65) != 0x8091A2B3C4D5E6F7ULL
        || (unsigned long long)__builtin_stdc_rotate_right((unsigned long long)0x0123456789ABCDEFLL, (long long)128) != 0x0123456789ABCDEFULL;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int vx = 0, nx = 0;
    unsigned char r = __builtin_stdc_rotate_left((vx++, (unsigned char)0x97), (nx++, (unsigned char)9));
    return vx != 1 || nx != 1 || r != 0x2F;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int vx = 0, nx = 0;
    unsigned char r = __builtin_stdc_rotate_right((vx++, (unsigned char)0x97), (nx++, (unsigned char)9));
    return vx != 1 || nx != 1 || r != 0xCB;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int vx = 0, nx = 0;
    unsigned long long r = __builtin_stdc_rotate_left((vx++, (unsigned long long)0x0123456789ABCDEFLL), (nx++, (long long)65));
    return vx != 1 || nx != 1 || r != 0x02468ACF13579BDELL;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int vx = 0, nx = 0;
    unsigned long long r = __builtin_stdc_rotate_right((vx++, (unsigned long long)0x0123456789ABCDEFLL), (nx++, (long long)65));
    return vx != 1 || nx != 1 || (unsigned long long)r != 0x8091A2B3C4D5E6F7ULL;
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile int n[6] = { 0, 1, 31, 32, 33, 64 };
    return (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[0]) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[1]) != 0x2468ACF2U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[2]) != 0x891A2B3CU
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[3]) != 0x12345679U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[4]) != 0x2468ACF2U
        || (unsigned int)__builtin_stdc_rotate_left((unsigned int)0x12345679, n[5]) != 0x12345679U;
}
#elif BUSTER_CASE == 16
int main(void)
{
    volatile long n[6] = { 0, 1, 63, 64, 65, 128 };
    return (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[0]) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[1]) != 0x8091A2B3C4D5E6F7UL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[2]) != 0x02468ACF13579BDEUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[3]) != 0x0123456789ABCDEFUL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[4]) != 0x8091A2B3C4D5E6F7UL
        || (unsigned long)__builtin_stdc_rotate_right((unsigned long)0x0123456789ABCDEFL, n[5]) != 0x0123456789ABCDEFUL;
}
#else
#error BUSTER_CASE must be 1..16
#endif
