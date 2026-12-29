// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <stddef.h>

#if !defined(BUSTER_CASE)
#error "BUSTER_CASE must be defined to 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    int x = 7, *p = &x;
    int ok = _Generic(1 ? p : 0, int *: 1, default: 0);
    int *r = 0 ? p : 0;
    return (ok && (1 ? p : 0) == p && r == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int ok = _Generic(1 ? NULL : (void *)0, void *: 1, default: 0);
    void *r = 0 ? (void *)0 : NULL;
    return (ok && r == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int x = 11, *ip = &x;
    void *vp = &x;
    int ok = _Generic(1 ? ip : vp, void *: 1, default: 0) &&
             _Generic(0 ? vp : ip, void *: 1, default: 0);
    return (ok && (1 ? ip : vp) == vp && (0 ? vp : ip) == ip) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int x = 13;
    const int *cp = &x;
    int ok = _Generic(1 ? cp : 0, const int *: 1, default: 0);
    const int *r = 0 ? cp : 0;
    return (ok && (1 ? cp : 0) == cp && r == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int a[2] = {1, 2};
    int (*pa)[2] = &a;
    int ok = _Generic(1 ? pa : 0, int (*)[2]: 1, default: 0);
    int (*r)[2] = 0 ? pa : 0;
    return (ok && (1 ? pa : 0) == pa && r == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int x = 16;
    void *vp = &x;
    int ok = _Generic(1 ? 0 : vp, void *: 1, default: 0);
    void *r = 1 ? 0 : vp;
    return (ok && r == NULL && (0 ? 0 : vp) == vp) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int x = 17, *p = &x;
    const int *cp = &x;
    int ok = _Generic(1 ? p : cp, const int *: 1, default: 0) &&
             _Generic(0 ? cp : p, const int *: 1, default: 0);
    return (ok && (1 ? p : cp) == p && (0 ? cp : p) == p) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int x = 19, *p = &x;
    volatile int *vp = &x;
    int ok = _Generic(1 ? p : vp, volatile int *: 1, default: 0) &&
             _Generic(0 ? vp : p, volatile int *: 1, default: 0);
    return (ok && (1 ? p : vp) == p && (0 ? vp : p) == p) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int x = 23;
    const int *cp = &x;
    volatile int *vp = &x;
    int ok = _Generic(1 ? cp : vp, const volatile int *: 1, default: 0) &&
             _Generic(0 ? vp : cp, const volatile int *: 1, default: 0);
    return (ok && (1 ? cp : vp) == &x && (0 ? vp : cp) == cp) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int x = 29;
    const int *cp = &x;
    volatile void *vvp = &x;
    int ok = _Generic(1 ? cp : vvp, const volatile void *: 1, default: 0) &&
             _Generic(0 ? vvp : cp, const volatile void *: 1, default: 0);
    return (ok && (1 ? cp : vvp) == cp && (0 ? vvp : cp) == vvp) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int x = 31;
    const void *cvp = &x;
    volatile int *vp = &x;
    int ok = _Generic(1 ? cvp : vp, const volatile void *: 1, default: 0) &&
             _Generic(0 ? vp : cvp, const volatile void *: 1, default: 0);
    return (ok && (1 ? cvp : vp) == vp && (0 ? vp : cvp) == cvp) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int x = 37, *z = 0;
    int *p = &x;
    int ok = _Generic(p == NULL, int: 1, default: 0) &&
             _Generic(0 != z, int: 1, default: 0);
    return (ok && p != NULL && z == NULL && p != 0 && z == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int x = 41, *p = &x;
    const int *cp = &x;
    volatile void *vp = &x;
    int ok = _Generic(cp == p, int: 1, default: 0) &&
             _Generic(p == vp, int: 1, default: 0);
    return (ok && cp == p && p == vp && cp != NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int a[3] = {1, 2, 3};
    int *p = &a[0], *q = &a[2];
    int ok = _Generic(p < q, int: 1, default: 0) &&
             _Generic(q > p, int: 1, default: 0);
    return (ok && p < q && q > p && p != q && q - p == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int a[3] = {2, 3, 5};
    int *p = &a[0];
    int ok = _Generic(1 ? a : p, int *: 1, default: 0) &&
             _Generic(0 ? p : a, int *: 1, default: 0);
    int *r = 1 ? a : p;
    return (ok && r == p && r[1] == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int m[2][3] = {{1, 2, 3}, {4, 5, 6}};
    int (*row)[3] = &m[0];
    int ok = _Generic(1 ? m : row, int (*)[3]: 1, default: 0) &&
             _Generic(0 ? row : m, int (*)[3]: 1, default: 0);
    int (*r)[3] = 1 ? m : row;
    return (ok && r == row && (*r)[2] == 3 && r[1][0] == 4) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
