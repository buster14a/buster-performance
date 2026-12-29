// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Standalone C23 differential controls for #6739: compile with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
_Static_assert(true);
int main(void)
{
    return true ? 0 : 1;
}
#elif BUSTER_CASE == 2
_Static_assert(true, "true constant has a message");
_Static_assert(!false, "false is false");
int main(void)
{
    return false ? 1 : 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int t = _Generic(true, _Bool: 1, default: 0);
    int f = _Generic(false, _Bool: 2, default: 0);
    if (t != 1 || f != 2) return 1;
    return !(true == 1 && false == 0);
}
#elif BUSTER_CASE == 4
struct S
{
    int tag;
    struct { int a; int b; };
};
int main(void)
{
    struct S s = { 1, { 2, 3 } };
    return !(s.tag == 1 && s.a == 2 && s.b == 3);
}
#elif BUSTER_CASE == 5
struct S
{
    _Static_assert(true);
    int a;
    struct { _Static_assert(sizeof(long) == 8, "LP64"); long b; };
};
int main(void)
{
    struct S s = { 4, { 8 } };
    return !(s.a == 4 && s.b == 8);
}
#elif BUSTER_CASE == 6
struct U
{
    union { _Static_assert(sizeof(int) == 4); unsigned u; long l; };
};
int main(void)
{
    struct U a = { 0 }, b = { 0 };
    a.u = 4294967295u; b.l = 5;
    return !(a.u == 4294967295u && b.l == 5);
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Static_assert(0b101 == 5, "binary literal");
    if (0B1100 != 12) return 1;
    if (0b1010 * 0b1010 != 100) return 2;
    return (0b11111111 >> 4) != 15;
}
#elif BUSTER_CASE == 8
_Static_assert(_Generic(0b1, int: 1, default: 0), "int");
_Static_assert(_Generic(0B1u, unsigned int: 1, default: 0), "uint");
_Static_assert(_Generic(0b1L, long: 1, default: 0), "long");
_Static_assert(_Generic(0b1ul, unsigned long: 1, default: 0), "ulong");
_Static_assert(_Generic(0b1ll, long long: 1, default: 0), "long long");
_Static_assert(_Generic(0b1ULL, unsigned long long: 1, default: 0), "ull");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 9
_Static_assert(0b11111111111111111111111111111111 == 4294967295u, "uint max");
_Static_assert(0b111111111111111111111111111111111 == 8589934591L, "above uint");
_Static_assert(0b1111111111111111111111111111111111111111111111111111111111111111 == 18446744073709551615ul, "ulong max");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int a[0b101 + 0B10];
    _Static_assert(sizeof a / sizeof a[0] == 7);
    a[6] = 6;
    return a[6] != 6;
}
#elif BUSTER_CASE == 11
_Static_assert(_Generic(2147483647, int: 1, default: 0), "decimal int");
_Static_assert(_Generic(2147483648, long: 1, default: 0), "decimal long");
_Static_assert(_Generic(0x7fffffff, int: 1, default: 0), "hex int");
_Static_assert(_Generic(0x80000000, unsigned int: 1, default: 0), "hex uint");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 12
_Static_assert(_Generic(4294967296, long: 1, default: 0), "decimal long");
_Static_assert(_Generic(0x100000000, long: 1, default: 0), "hex long");
_Static_assert(_Generic(0b111111111111111111111111111111111, long: 1, default: 0), "binary long");
_Static_assert(_Generic(0b11111111111111111111111111111111, unsigned int: 1, default: 0), "binary uint");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 13
_Static_assert(_Generic(9223372036854775807, long: 1, default: 0), "long max");
_Static_assert(_Generic(0x8000000000000000, unsigned long: 1, default: 0), "hex 2^63");
_Static_assert(_Generic(0b1111111111111111111111111111111111111111111111111111111111111111, unsigned long: 1, default: 0), "binary ulong max");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 14
int main(void)
{
    if (_Generic(0xffffffffu + 1, unsigned int: 1, default: 0) != 1) return 1;
    if (_Generic(0 ? -1 : 0u, unsigned int: 1, default: 0) != 1) return 2;
    if (_Generic(0xffffffffu + -1L, long: 1, default: 0) != 1) return 3;
    if (0xffffffffu + 1 != 0 || 0xffffffffu + 2 != 1) return 4;
    return 0;
}
#elif BUSTER_CASE == 15
int main(void)
{
    long a = 0x80000000;
    long b = 2147483648;
    unsigned long c = 0xffffffffffffffff;
    unsigned long d = 18446744073709551615UL;
    if (a != b || c != d) return 1;
    return (unsigned long)-1 != c;
}
#elif BUSTER_CASE == 16
_Static_assert((long)0x80000000 == 2147483648, "hex to decimal");
_Static_assert((unsigned)0b1111 == 15u);
int main(void)
{
    unsigned x = 0b11111111111111111111111111111111;
    return !(x == 0xffffffffu && (long)x == 4294967295L);
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
