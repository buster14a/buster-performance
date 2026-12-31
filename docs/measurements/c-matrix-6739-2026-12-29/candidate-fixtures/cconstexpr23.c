// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if BUSTER_CASE == 1
constexpr int k = 42;
_Static_assert(k == 42, "file-scope constexpr");
int main(void)
{
    return !(k == 42);
}
#elif BUSTER_CASE == 2
int main(void)
{
    constexpr int k = -17;
    _Static_assert(k == -17, "block-scope constexpr");
    return !(k == -17);
}
#elif BUSTER_CASE == 3
constexpr int x = 1;
int main(void)
{
    int seen = 0; _Static_assert(x == 1, "file x");
    { constexpr int x = 2; _Static_assert(x == 2, "block x"); seen += x;
      { constexpr int x = 3; _Static_assert(x == 3, "inner x"); seen += x; } }
    return !(x == 1 && seen == 5);
}
#elif BUSTER_CASE == 4
constexpr int k = 7;
enum E { A = k, B = k + 2, C = k * 3 };
_Static_assert(A == 7 && B == 9 && C == 21, "enum values");
int main(void)
{
    return !(A == 7 && B == 9 && C == 21);
}
#elif BUSTER_CASE == 5
constexpr unsigned int u = 4000000000u;
constexpr long long s = -1234567890123LL;
_Static_assert(u > 2147483647u && s < -1234567890122LL, "integer types");
int main(void)
{
    return !(u + 1u == 4000000001u && s == -1234567890123LL);
}
#elif BUSTER_CASE == 6
constexpr int a = 5;
constexpr int b = a * 3;
constexpr long c = b + 2L;
_Static_assert(b == 15 && c == 17, "derived constexpr");
int main(void)
{
    return !(a == 5 && b == 15 && c == 17);
}
#elif BUSTER_CASE == 7
constexpr int base = 10;
int main(void)
{
    constexpr int a = base + 4;
    constexpr unsigned int b = a * 2u;
    _Static_assert(a == 14 && b == 28u, "block derived");
    return !(a == 14 && b == 28u);
}
#elif BUSTER_CASE == 8
constexpr int N = 5;
int table[N];
_Static_assert(sizeof table == N * sizeof(int), "file array bound");
int main(void)
{
    table[N - 1] = 8;
    return !(sizeof table == 5 * sizeof(int) && table[N - 1] == 8);
}
#elif BUSTER_CASE == 9
int main(void)
{
    constexpr int N = 3;
    int a[N + 1];
    _Static_assert(sizeof a == 4 * sizeof(int), "block array bound");
    a[N] = 9;
    return !(sizeof a == 4 * sizeof(int) && a[N] == 9);
}
#elif BUSTER_CASE == 10
constexpr int a[4] = { 3, 1, 4, 1 };
_Static_assert(sizeof a == 4 * sizeof(int), "array constexpr");
int main(void)
{
    return !(a[0] == 3 && a[1] == 1 && a[2] == 4 && a[3] == 1);
}
#elif BUSTER_CASE == 11
int main(void)
{
    constexpr int base = 2;
    constexpr int a[3] = { base, base * 2, base * 3 };
    _Static_assert(sizeof a == 3 * sizeof(int), "block array");
    return !(a[0] == 2 && a[1] == 4 && a[2] == 6);
}
#elif BUSTER_CASE == 12
struct S { int x; long y; };
constexpr struct S s = { 11, 22L };
_Static_assert(sizeof s == sizeof(struct S), "struct constexpr");
int main(void)
{
    return !(s.x == 11 && s.y == 22L);
}
#elif BUSTER_CASE == 13
struct S { int a; int b; };
int main(void)
{
    constexpr int k = 4;
    constexpr struct S s = { k, k + 3 };
    _Static_assert(sizeof s == sizeof(struct S), "block struct");
    return !(s.a == 4 && s.b == 7);
}
#elif BUSTER_CASE == 14
constexpr int k = 9;
_Static_assert(_Generic(k, int: 1, default: 0) == 1, "value unqualified");
_Static_assert(_Generic(&k, const int *: 1, default: 0) == 1, "address const");
int main(void)
{
    return !(_Generic(k, int: 1, default: 0) == 1 &&
             _Generic(&k, const int *: 1, default: 0) == 1);
}
#elif BUSTER_CASE == 15
int main(void)
{
    constexpr int k = 6;
    enum Local { L0 = k, L1 = k + 1 };
    _Static_assert(L0 == 6 && L1 == 7, "block enum");
    return !(L0 == 6 && L1 == 7);
}
#elif BUSTER_CASE == 16
constexpr int target = 3;
int main(void)
{
    constexpr int hit = 3;
    switch (hit)
    {
    case target: return 0;
    default: return 1;
    }
}
#else
#error "BUSTER_CASE must be defined to 1 through 16"
#endif
