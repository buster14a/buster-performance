/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */

#if BUSTER_CASE == 1
enum E { EA, EB, EC };
int main(void)
{
    enum E v = EB;
    return (EA == 0 && EB == 1 && EC == 2 && (int)v == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 2
enum Tag { A = -4, B, C = 9, D, E0 = 0, F };
int main(void)
{
    return (A == -4 && B == -3 && C == 9 && D == 10 && E0 == 0 && F == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 3
enum E { A = 3, B = A * 4 + 1, C = (B << 1) - A, D = (C & 31) ^ A };
int main(void)
{
    enum E v = D;
    return (B == 13 && C == 23 && D == 20 && (int)v == 20) ? 0 : 1;
}
#elif BUSTER_CASE == 4
enum E { A = -7, B = 9 };
int main(void)
{
    return (sizeof(A) == sizeof(int) && sizeof(B) == sizeof(int)
        && sizeof(A + B) == sizeof(int) && sizeof(-A) == sizeof(int)) ? 0 : 1;
}
#elif BUSTER_CASE == 5
enum { N = 5, K = 8 };
int main(void)
{
    int a[N];
    int i;
    for (i = 0; i < N; i = i + 1)
        a[i] = K + i;
    return (sizeof a == N * sizeof(int) && a[0] == 8 && a[4] == 12) ? 0 : 1;
}
#elif BUSTER_CASE == 6
enum E { X = 1, Y = 2 };
int main(void)
{
    enum E outer = Y;
    {
        enum E { X = 10, Z = 20 } inner = Z;
        if (X != 10 || (int)inner != 20) return 1;
    }
    return (X == 1 && (int)outer == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 7
enum E { K = 3 };
static int f(void)
{
    enum E { K = 8, M };
    return K + M;
}
int main(void)
{
    return (f() == 17 && K == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 8
enum { C = 4, D = 5 };
int main(void)
{
    int r = C;
    {
        int C = 9;
        r += C;
    }
    return (r == 13 && C == 4 && D == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 9
struct E { int x; };
int main(void)
{
    struct E s = { 2 };
    {
        enum E { A = 3 } e = A;
        if ((int)e != 3) return 1;
    }
    return (s.x == 2 && sizeof(struct E) >= sizeof(int)) ? 0 : 1;
}
#elif BUSTER_CASE == 10
enum A { A0 = 5, A1 };
enum B { B0 = 7, B1 };
int main(void)
{
    enum A a = A1;
    enum B b = B1;
    return ((int)a == 6 && (int)b == 8 && A0 != B0) ? 0 : 1;
}
#elif BUSTER_CASE == 11
enum A { X = 3, Y = X + 2 };
enum B { Z = X * Y, W = Z, V };
int main(void)
{
    return (Y == 5 && Z == 15 && W == 15 && V == 16) ? 0 : 1;
}
#elif BUSTER_CASE == 12
enum E { HIGH = 2147483646, HIGH_NEXT };
int main(void)
{
    enum E v = HIGH_NEXT;
    return (HIGH == 2147483646 && (int)v == 2147483647
        && sizeof(HIGH_NEXT) == sizeof(int)) ? 0 : 1;
}
#elif BUSTER_CASE == 13
enum E { LOW = -2147483647 - 1, LOW_NEXT };
int main(void)
{
    return (LOW == -2147483647 - 1 && LOW_NEXT == -2147483647
        && sizeof(LOW) == sizeof(int)) ? 0 : 1;
}
#elif BUSTER_CASE == 14
enum E { A = 7, B = -3, C = 2 };
int main(void)
{
    return (A * B == -21 && A + B == 4 && A / C == 3 && A % C == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 15
enum E { NEG = -2, NEXT, FIVE = 5 };
int main(void)
{
    switch ((enum E)NEXT)
    {
        case NEG: return 1; case FIVE: return 1;
        case NEXT: return 0;
        default: return 1;
    }
}
#elif BUSTER_CASE == 16
enum E { S = sizeof(int), N = S * 2 };
int main(void)
{
    char a[N];
    return (S == sizeof(int) && sizeof a == N) ? 0 : 1;
}
#else
#error BUSTER_CASE must be 1..16
#endif
