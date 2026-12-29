// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Valid ISO C99 restrict and adjusted-array-parameter controls; select -DBUSTER_CASE=1..16.
#if BUSTER_CASE == 1
int main(void)
{
    int a[2] = { 1, 2 };
    {
        int *restrict p = a;
        p[0] += 3;
        p[1] = p[0] + 4;
    }
    return !(a[0] == 4 && a[1] == 8);
}
#elif BUSTER_CASE == 2
int copy(int n, const int *restrict src, int *restrict dst)
{
    for (int i = 0; i < n; ++i) dst[i] = src[i] + 1;
    return dst[n - 1];
}
int main(void)
{
    int a[3] = { 1, 2, 3 }, b[3] = { 0 }, r = copy(3, a, b);
    return !(r == 4 && b[0] == 2 && b[1] == 3 && b[2] == 4);
}
#elif BUSTER_CASE == 3
int bump(int a[restrict 4])
{
    a[1] += a[0];
    return a[1] + a[2] + a[3];
}
int main(void)
{
    int a[4] = { 2, 4, 6, 8 }, r = bump(a);
    return !(r == 20 && a[1] == 6);
}
#elif BUSTER_CASE == 4
int bump4(int a[restrict static 4]);
int bump4(int *restrict a)
{
    return (a[0] += a[3]);
}
int main(void)
{
    int a[5] = { 2, 2, 3, 4, 5 }, r = bump4(a);
    return !(r == 6 && a[0] == 6 && a[4] == 5);
}
#elif BUSTER_CASE == 5
int main(void)
{
    int a[3] = { 1, 2, 3 };
    int *const restrict p = a;
    p[1] = p[0] + p[2];
    p[2] += 2;
    int sum = p[0] + p[1] + p[2];
    return !(sum == 10);
}
#elif BUSTER_CASE == 6
int main(void)
{
    int a[2] = { 7, 8 };
    volatile int *restrict p = a;
    p[0] += p[1];
    return !(p[0] == 15 && p[1] == 8);
}
#elif BUSTER_CASE == 7
int main(void)
{
    int a[2] = { 1, 2 }, r;
    int *restrict p = a;
    {
        p[0] += p[1];
        r = p[0];
    }
    return !(r == 3);
}
#elif BUSTER_CASE == 8
int main(void)
{
    int a[2] = { 5, 7 };
    {
        int *restrict p = a;
        p[0] += p[1];
    }
    a[1] = a[0] + 1;
    return !(a[0] == 12 && a[1] == 13);
}
#elif BUSTER_CASE == 9
int sum4(const int a[const restrict 4])
{
    return a[0] + a[1] + a[2] + a[3];
}
int main(void)
{
    const int a[4] = { 1, 3, 5, 7 };
    return !(sum4(a) == 16);
}
#elif BUSTER_CASE == 10
int fill4(int a[restrict static 4])
{
    return (a[0] = 1, a[1] = 2, a[2] = 3, a[3] = 4);
}
int main(void)
{
    int a[4] = { 0 };
    int (*fp)(int [restrict static 4]) = fill4;
    return !(fp(a) == 4 && a[0] == 1 && a[1] == 2 && a[2] == 3 && a[3] == 4);
}
#elif BUSTER_CASE == 11
int bump3(int a[restrict *]);
int bump3(int *restrict a)
{
    return (a[0] += a[2]);
}
int main(void)
{
    int a[3] = { 2, 4, 6 }, r = bump3(a);
    return !(r == 8 && a[0] == 8 && a[1] == 4);
}
#elif BUSTER_CASE == 12
int mix(int a[restrict static 4], const int b[restrict 4], int out[restrict 4])
{
    for (int i = 0; i < 4; ++i) out[i] = a[i] + b[i]; return out[0] + out[3];
}
int main(void)
{
    int a[4] = { 1, 2, 3, 4 }, out[4] = { 0 }; const int b[4] = { 10, 20, 30, 40 };
    int r = mix(a, b, out);
    return !(r == 55 && out[0] == 11 && out[1] == 22 && out[2] == 33 && out[3] == 44);
}
#elif BUSTER_CASE == 13
int twice(int (*fn)(int), int *restrict out)
{
    out[0] = fn(4); return (out[1] = fn(out[0]));
}
int inc(int x) { return x + 1; }
int main(void)
{
    int a[2] = { 0 }, r; int (*fp)(int (*)(int), int *restrict) = twice; r = fp(inc, a);
    return !(r == 6 && a[0] == 5 && a[1] == 6);
}
#elif BUSTER_CASE == 14
int main(void)
{
    int a[1] = { 3 }, copy[1];
    {
        int *restrict p = a, *q = p;
        copy[0] = (p[0] += 5, q[0]);
    }
    return !(a[0] == 8 && copy[0] == 8);
}
#elif BUSTER_CASE == 15
int main(void)
{
    int a[3] = { 1, 2, 3 };
    {
        int *restrict p = &a[1];
        p[0] *= 5;
        p[1] += p[0];
    }
    return !(a[0] == 1 && a[1] == 10 && a[2] == 13);
}
#elif BUSTER_CASE == 16
int main(void)
{
    int a[2][4] = { { 1, 2, 3, 4 }, { 5, 6, 7, 8 } };
    {
        int (*restrict p)[4] = a;
        p[0][1] += p[1][3];
        p[1][0] = p[0][1] + 2;
    }
    return !(a[0][1] == 10 && a[1][0] == 12);
}
#else
#error "define BUSTER_CASE to 1..16"
#endif
