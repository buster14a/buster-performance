// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Independent GNU17 controls for GCC 16 __builtin_bswap128 (#6758), selected by -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
// All 16 byte lanes hold distinct values.
int main(void)
{
    unsigned __int128 in = (((unsigned __int128)0x0001020304050607ULL << 64) | 0x08090a0b0c0d0e0fULL);
    unsigned __int128 want = (((unsigned __int128)0x0f0e0d0c0b0a0908ULL << 64) | 0x0706050403020100ULL);
    return __builtin_bswap128(in) != want;
}
#elif BUSTER_CASE == 2
// The result has exactly the unsigned __int128 type.
_Static_assert(_Generic(__builtin_bswap128((unsigned __int128)0), unsigned __int128: 1, default: 0), "bswap128 type");
int main(void)
{
    return __builtin_bswap128((unsigned __int128)1) != ((unsigned __int128)1 << 120);
}
#elif BUSTER_CASE == 3
// Double reversal is the identity, while one reversal is not.
int main(void)
{
    unsigned __int128 in = (((unsigned __int128)0x80ff7f00817f0080ULL << 64) | 0x0001020304050607ULL);
    unsigned __int128 once = __builtin_bswap128(in);
    return __builtin_bswap128(once) != in || once == in;
}
#elif BUSTER_CASE == 4
// A post-increment argument is evaluated exactly once.
int main(void)
{
    unsigned __int128 in = (((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL);
    unsigned __int128 old = in;
    unsigned __int128 out = __builtin_bswap128(in++);
    return in != old + 1 || out != (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 5
// A converted 64-bit value widens with zero high bytes and reverses into the high half.
int main(void)
{
    unsigned long long in = 0x0102030405060708ULL;
    unsigned __int128 out = __builtin_bswap128((unsigned __int128)in);
    return (unsigned long long)(out >> 64) != 0x0807060504030201ULL || (unsigned long long)out != 0;
}
#elif BUSTER_CASE == 6
// Memory bytes loaded into and stored from an unsigned __int128 object reverse.
int main(void)
{
    unsigned char a[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    unsigned __int128 v = 0;
    unsigned char *p = (unsigned char *)&v;
    for (int i = 0; i < 16; ++i) { p[i] = a[i]; }
    v = __builtin_bswap128(v);
    int bad = 0;
    for (int i = 0; i < 16; ++i) { bad |= p[i] != a[15 - i]; }
    return bad;
}
#elif BUSTER_CASE == 7
// Volatile source and destination still reverse every byte.
int main(void)
{
    volatile unsigned __int128 v = (((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL);
    unsigned __int128 out = __builtin_bswap128(v);
    v = out;
    return v != (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 8
// Register variables work as input and output values.
int main(void)
{
    register unsigned __int128 in = (((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL);
    register unsigned __int128 out = __builtin_bswap128(in);
    return out != (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 9
// Pointer dereference supplies the argument and receives the result.
int main(void)
{
    unsigned __int128 slot = (((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL);
    unsigned __int128 *p = &slot;
    *p = __builtin_bswap128(*p);
    return slot != (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 10
// A swapped 128-bit result is passed as a function argument.
static int case10_check(unsigned __int128 value)
{
    return value == (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
int main(void)
{
    return !case10_check(__builtin_bswap128((((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL)));
}
#elif BUSTER_CASE == 11
// A swapped 128-bit result is returned from a function taking an unsigned __int128 argument.
static unsigned __int128 case11_swap(unsigned __int128 value)
{
    return __builtin_bswap128(value);
}
int main(void)
{
    return case11_swap((((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL)) !=
        (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 12
// A static assertion is a constant-expression context.
_Static_assert(__builtin_bswap128((unsigned __int128)1) == ((unsigned __int128)1 << 120), "bswap128 constant");
int main(void)
{
    return __builtin_bswap128((unsigned __int128)1) != ((unsigned __int128)1 << 120);
}
#elif BUSTER_CASE == 13
// A static initializer is a constant-expression context.
static const unsigned __int128 case13_swapped =
    __builtin_bswap128((((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL));
int main(void)
{
    return case13_swapped != (((unsigned __int128)0x100f0e0d0c0b0a09ULL << 64) | 0x0807060504030201ULL);
}
#elif BUSTER_CASE == 14
// Each byte lane independently moves to its mirrored byte position.
int main(void)
{
    int bad = 0;
    for (int n = 0; n < 16; ++n)
    {
        unsigned __int128 b = (unsigned __int128)(0xa0u + (unsigned)n);
        bad |= __builtin_bswap128(b << (8 * n)) != (b << (8 * (15 - n)));
    }
    return bad;
}
#elif BUSTER_CASE == 15
// The 128-bit result converts cleanly into its two 64-bit halves.
int main(void)
{
    unsigned __int128 out = __builtin_bswap128((((unsigned __int128)0x0102030405060708ULL << 64) | 0x090a0b0c0d0e0f10ULL));
    unsigned long long hi = (unsigned long long)(out >> 64);
    unsigned long long lo = (unsigned long long)out;
    return hi != 0x100f0e0d0c0b0a09ULL || lo != 0x0807060504030201ULL;
}
#elif BUSTER_CASE == 16
// The low bit of each boundary byte moves with its byte.
int main(void)
{
    unsigned __int128 one = 1;
    unsigned __int128 top = (unsigned __int128)1 << 120;
    unsigned __int128 ones = ~(unsigned __int128)0;
    return __builtin_bswap128(one) != top || __builtin_bswap128(top) != one || __builtin_bswap128(ones) != ones;
}
#else
#error "Define BUSTER_CASE to a value in 1..16"
#endif
