// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if !defined(BUSTER_CASE)
#error "Define BUSTER_CASE to an integer from 1 to 16"
#elif BUSTER_CASE == 1
int main(void)
{
    int n = 5;
    int a[n];
    int i;
    for (i = 0; i < n; ++i) a[i] = i * 3;
    return sizeof a == (unsigned long)n * sizeof(int) && a[4] == 12 ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int n = 2;
    int a[n++ + 1];
    unsigned long s1 = sizeof a;
    unsigned long s2 = sizeof a;
    a[2] = 9;
    return n == 3 && s1 == 3 * sizeof(int) && s2 == s1 && a[2] == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int n = 4;
    unsigned long s1 = sizeof(int[n++]);
    unsigned long s2 = sizeof(int[n++]);
    return n == 6 && s1 == 4 * sizeof(int) && s2 == 5 * sizeof(int) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int n = 3;
    int a[2][n];
    int (*p)[n] = a;
    a[1][2] = 12;
    p[1][2] += 5;
    return sizeof p == sizeof(int *) && sizeof *p == (unsigned long)n * sizeof(int) &&
           a[1][2] == 17 ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int n = 4;
    typedef int A[n];
    A a;
    unsigned long s = sizeof(A);
    a[3] = 11;
    return s == (unsigned long)n * sizeof(int) && sizeof a == s && a[3] == 11 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int n = 3;
    typedef int A[n++];
    n += 4;
    A a;
    unsigned long s1 = sizeof(A);
    unsigned long s2 = sizeof a;
    return n == 8 && s1 == 3 * sizeof(int) && s2 == s1 ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int n = 2, m = 3;
    int a[n][m];
    a[1][2] = 6;
    return sizeof a == (unsigned long)n * m * sizeof(int) &&
           sizeof a[0] == (unsigned long)m * sizeof(int) && a[1][2] == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int n = 2, m = 4;
    typedef int M[n][m];
    M x;
    x[1][3] = 7;
    return sizeof(M) == (unsigned long)n * m * sizeof(int) &&
           sizeof x[0] == (unsigned long)m * sizeof(int) && x[1][3] == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int n = 3, x = 21;
    int *a[n];
    a[2] = &x;
    return sizeof a == (unsigned long)n * sizeof(int *) && *a[2] == 21 ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int n = 4;
    typedef int A[n];
    A a;
    A *p = &a;
    return sizeof p == sizeof(int *) &&
           sizeof *p == (unsigned long)n * sizeof(int) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int n = 4, i = 1;
    int a[n];
    unsigned long s = sizeof a[i++];
    return i == 1 && s == sizeof(int) &&
           sizeof a / sizeof a[0] == (unsigned long)n ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int n = 3;
    int a[n];
    int b[sizeof a / sizeof a[0]];
    b[2] = 4;
    return sizeof b == sizeof a &&
           sizeof b / sizeof b[0] == (unsigned long)n && b[2] == 4 ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int n = 3;
    int a[2][n];
    int (*p)[n] = a;
    unsigned long s = sizeof *p++;
    return s == (unsigned long)n * sizeof(int) && p == a + 1 ? 0 : 1;
}
#elif BUSTER_CASE == 14
static unsigned long f(int n, int a[n])
{
    (void)n;
    return sizeof a;
}
int main(void)
{
    int a[3] = {1, 2, 3};
    return f(3, a) == sizeof(int *) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int n = 1, total = 0, i;
    for (i = 0; i < 3; ++i) {
        typedef int A[n++];
        total += (int)(sizeof(A) / sizeof(int));
    }
    return n == 4 && total == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int n = 3;
    typedef int A[n];
    unsigned long s = sizeof(A[2]);
    return s == 2 * (unsigned long)n * sizeof(int) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
