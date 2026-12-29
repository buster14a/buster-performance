// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplementary compatibility cases for #6739: integer absolute-value library builtins on Linux x86-64 LP64.
// Compile one case with -DBUSTER_CASE=1..16; it returns 0 exactly when its property holds.

#if BUSTER_CASE == 1
int main(void)
{
    return !(_Generic(__builtin_abs(0), int: 1, default: 0) &&
             _Generic(__builtin_abs((short)-1), int: 1, default: 0));
}
#elif BUSTER_CASE == 2
int main(void)
{
    return !(_Generic(__builtin_labs(0), long: 1, default: 0) &&
             _Generic(__builtin_labs(0L), long: 1, default: 0));
}
#elif BUSTER_CASE == 3
int main(void)
{
    return !(_Generic(__builtin_llabs(0), long long: 1, default: 0) &&
             _Generic(__builtin_llabs(0LL), long long: 1, default: 0));
}
#elif BUSTER_CASE == 4
int main(void)
{
    int pos = 37;
    int zero = 0;
    int neg = -37;
    return !(__builtin_abs(pos) == 37 && __builtin_abs(zero) == 0 && __builtin_abs(neg) == 37);
}
#elif BUSTER_CASE == 5
int main(void)
{
    long pos = 37L;
    long zero = 0L;
    long neg = -37L;
    return !(__builtin_labs(pos) == 37L && __builtin_labs(zero) == 0L && __builtin_labs(neg) == 37L);
}
#elif BUSTER_CASE == 6
int main(void)
{
    long long pos = 37LL;
    long long zero = 0LL;
    long long neg = -37LL;
    return !(__builtin_llabs(pos) == 37LL && __builtin_llabs(zero) == 0LL && __builtin_llabs(neg) == 37LL);
}
#elif BUSTER_CASE == 7
int main(void)
{
    volatile int pos = 41;
    volatile int zero = 0;
    volatile int neg = -41;
    return !(__builtin_abs(pos) == 41 && __builtin_abs(zero) == 0 && __builtin_abs(neg) == 41);
}
#elif BUSTER_CASE == 8
int main(void)
{
    volatile long pos = 41L;
    volatile long zero = 0L;
    volatile long neg = -41L;
    return !(__builtin_labs(pos) == 41L && __builtin_labs(zero) == 0L && __builtin_labs(neg) == 41L);
}
#elif BUSTER_CASE == 9
int main(void)
{
    volatile long long pos = 41LL;
    volatile long long zero = 0LL;
    volatile long long neg = -41LL;
    return !(__builtin_llabs(pos) == 41LL && __builtin_llabs(zero) == 0LL && __builtin_llabs(neg) == 41LL);
}
#elif BUSTER_CASE == 10
int main(void)
{
    volatile int pos = 2147483647;
    volatile int neg = -2147483647;
    return !(__builtin_abs(pos) == 2147483647 && __builtin_abs(neg) == 2147483647);
}
#elif BUSTER_CASE == 11
int main(void)
{
    volatile long pos = 9223372036854775807L;
    volatile long neg = -9223372036854775807L;
    return !(__builtin_labs(pos) == 9223372036854775807L && __builtin_labs(neg) == 9223372036854775807L);
}
#elif BUSTER_CASE == 12
int main(void)
{
    volatile long long pos = 9223372036854775807LL;
    volatile long long neg = -9223372036854775807LL;
    return !(__builtin_llabs(pos) == 9223372036854775807LL && __builtin_llabs(neg) == 9223372036854775807LL);
}
#elif BUSTER_CASE == 13
int main(void)
{
    volatile int n = -9;
    int r = __builtin_abs(n++);
    return !(r == 9 && n == -8);
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile long n = -8L;
    long r = __builtin_labs(--n);
    return !(r == 9L && n == -9L);
}
#elif BUSTER_CASE == 15
int main(void)
{
    volatile long long n = -6LL;
    long long r = __builtin_llabs(++n);
    return !(r == 5LL && n == -5LL);
}
#elif BUSTER_CASE == 16
int main(void)
{
    signed char c = -128;
    short s = -32768;
    unsigned short u = 65535;
    return !(_Generic(__builtin_abs((short)-32768), int: 1, default: 0) &&
             __builtin_abs((short)-32768) == 32768 && __builtin_abs(c) == 128 && __builtin_abs(s) == 32768 &&
             __builtin_abs(u) == 65535);
}
#else
#error "define BUSTER_CASE to an integer from 1 to 16"
#endif
