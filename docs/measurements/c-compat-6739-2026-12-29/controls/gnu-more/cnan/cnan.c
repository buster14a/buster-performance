// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU17 quiet-NaN controls for __builtin_nan/nanf/nanl on Linux x86-64 LP64.
#if BUSTER_CASE == 1
int main(void)
{
    double x = __builtin_nan("");
    unsigned long long u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nan(""), double: 0, default: 1) | (u != 0x7ff8000000000000ULL);
}
#elif BUSTER_CASE == 2
int main(void)
{
    double x = __builtin_nan("123");
    unsigned long long u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nan("123"), double: 0, default: 1) | (u != 0x7ff800000000007bULL);
}
#elif BUSTER_CASE == 3
int main(void)
{
    double x = __builtin_nan("0x123");
    unsigned long long u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nan("0x123"), double: 0, default: 1) | (u != 0x7ff8000000000123ULL);
}
#elif BUSTER_CASE == 4
static const double x = __builtin_nan("");
int main(void)
{
    unsigned long long u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nan(""), double: 0, default: 1) | (u != 0x7ff8000000000000ULL);
}
#elif BUSTER_CASE == 5
static const double a = __builtin_nan("123"), b = __builtin_nan("0x123");
int main(void)
{
    unsigned long long u, v;
    __builtin_memcpy(&u, &a, sizeof u);
    __builtin_memcpy(&v, &b, sizeof v);
    return _Generic(__builtin_nan("123"), double: 0, default: 1) | (u != 0x7ff800000000007bULL) | (v != 0x7ff8000000000123ULL);
}
#elif BUSTER_CASE == 6
int main(void)
{
    float x = __builtin_nanf("");
    unsigned int u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nanf(""), float: 0, default: 1) | (u != 0x7fc00000u);
}
#elif BUSTER_CASE == 7
int main(void)
{
    float x = __builtin_nanf("123");
    unsigned int u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nanf("123"), float: 0, default: 1) | (u != 0x7fc0007bu);
}
#elif BUSTER_CASE == 8
int main(void)
{
    float x = __builtin_nanf("0x123");
    unsigned int u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nanf("0x123"), float: 0, default: 1) | (u != 0x7fc00123u);
}
#elif BUSTER_CASE == 9
static const float x = __builtin_nanf("");
int main(void)
{
    unsigned int u;
    __builtin_memcpy(&u, &x, sizeof u);
    return _Generic(__builtin_nanf(""), float: 0, default: 1) | (u != 0x7fc00000u);
}
#elif BUSTER_CASE == 10
static const float a = __builtin_nanf("123"), b = __builtin_nanf("0x123");
int main(void)
{
    unsigned int u, v;
    __builtin_memcpy(&u, &a, sizeof u);
    __builtin_memcpy(&v, &b, sizeof v);
    return _Generic(__builtin_nanf("123"), float: 0, default: 1) | (u != 0x7fc0007bu) | (v != 0x7fc00123u);
}
#elif BUSTER_CASE == 11
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    long double x = __builtin_nanl("");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl(""), long double: 0, default: 1) | (w[0] != 0xc000000000000000ULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#elif BUSTER_CASE == 12
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    long double x = __builtin_nanl("123");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl("123"), long double: 0, default: 1) | (w[0] != 0xc00000000000007bULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#elif BUSTER_CASE == 13
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    long double x = __builtin_nanl("0x123");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl("0x123"), long double: 0, default: 1) | (w[0] != 0xc000000000000123ULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#elif BUSTER_CASE == 14
static const long double x = __builtin_nanl("");
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl(""), long double: 0, default: 1) | (w[0] != 0xc000000000000000ULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#elif BUSTER_CASE == 15
static const long double x = __builtin_nanl("123");
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl("123"), long double: 0, default: 1) | (w[0] != 0xc00000000000007bULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#elif BUSTER_CASE == 16
static const long double x = __builtin_nanl("0x123");
int main(void)
{
    _Static_assert(sizeof(long double) == 16, "x87 long double is 16 bytes");
    unsigned long long w[2];
    __builtin_memcpy(w, &x, sizeof w);
    return _Generic(__builtin_nanl("0x123"), long double: 0, default: 1) | (w[0] != 0xc000000000000123ULL) | ((w[1] & 0xffffULL) != 0x7fffULL);
}
#else
#error "BUSTER_CASE must be 1 through 16"
#endif
