// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU __alignof and __alignof__ spelling aliases (#6842), selected by -DBUSTER_CASE=1..16.
#if BUSTER_CASE == 1
int main(void)
{
    return (__alignof(int) == 4 && __alignof__(int) == 4) ? 0 : 1;
}
#elif BUSTER_CASE == 2
struct S
{
    char c;
    double d;
};
int main(void)
{
    return (__alignof(struct S) == 8 && __alignof__(struct S) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 3
union U
{
    char c;
    double d;
};
int main(void)
{
    return (__alignof(union U) == 8 && __alignof__(union U) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    return (__alignof(int[3]) == 4 && __alignof__(int[3]) == 4 &&
            __alignof(double[2]) == 8 && __alignof__(double[2]) == 8 &&
            __alignof(char[5]) == 1 && __alignof__(char[5]) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int i = 0;
    double d = 0.0;
    int a[3] = { 0 };
    return (__alignof(i) == 4 && __alignof__(i) == 4 &&
            __alignof(d) == 8 && __alignof__(d) == 8 &&
            __alignof(a) == 4 && __alignof__(a) == 4) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int i = 0;
    int a[4] = { 0 };
    int x = __alignof(i++);
    int y = __alignof__(a[i++]);
    return (x == 4 && y == 4 && i == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 7
typedef int I16 __attribute__((aligned(16)));
int main(void)
{
    I16 x = 0;
    return (__alignof(I16) == 16 && __alignof__(I16) == 16 &&
            __alignof(x) == 16 && __alignof__(x) == 16) ? 0 : 1;
}
#elif BUSTER_CASE == 8
typedef int I1 __attribute__((aligned(1)));
typedef I1 I1Again;
int main(void)
{
    I1 x = 0;
    I1Again y = 0;
    return (__alignof(I1) == 1 && __alignof__(I1) == 1 && __alignof(I1Again) == 1 &&
            __alignof__(I1Again) == 1 && __alignof__(x) == 1 && __alignof__(y) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 9
typedef int I64 __attribute__((aligned(64)));
int main(void)
{
    I64 x = 0;
    I64* p = &x;
    return (__alignof__(*p) == 64 && __alignof(*p) == 64 &&
            __alignof__(I64) == 64 && __alignof(p) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 10
struct A
{
    int i __attribute__((aligned(16)));
};
int main(void)
{
    struct A a, *p = &a;
    return (__alignof(struct A) == 16 && __alignof__(p->i) == 16 && __alignof(p->i) == 16 && __alignof__(*p) == 16) ? 0 : 1;
}
#elif BUSTER_CASE == 11
struct S
{
    int* p;
};
int main(void)
{
    struct S s = { &(int){ 0 } };
    return (__alignof(s.p) == 8 && __alignof__(s.p) == 8 && __alignof__(*s.p) == 4 && __alignof(*s.p) == 4) ? 0 : 1;
}
#elif BUSTER_CASE == 12
struct S
{
    double d;
};
int main(void)
{
    struct S s, *p = &s;
    return (__alignof__(*p) == 8 && __alignof(*p) == 8 && __alignof__(p->d) == 8 && __alignof(p->d) == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 13
struct __attribute__((packed)) P
{
    char c;
    int i;
} p, *q = &p;
int main(void)
{
    return (__alignof__(p.i) == 1 && __alignof(p.i) == 1 && __alignof__(q->i) == 1 && __alignof(q->i) == 1 && __alignof__(struct P) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 14
struct __attribute__((packed)) Q
{
    int i;
} q, *p = &q;
int main(void)
{
    return (__alignof__(struct Q) == 1 && __alignof(struct Q) == 1 && __alignof__(*p) == 1 && __alignof(*p) == 1 && __alignof__(p) == 8 && __alignof__(p->i) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 15
struct R
{
    int a;
    int i __attribute__((packed));
} r, *p = &r;
int main(void)
{
    return (__alignof__(struct R) == 4 && __alignof__(p->a) == 4 && __alignof__(p->i) == 1 && __alignof(p->i) == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int a[__alignof(int)];
int b[__alignof__(double)];
int main(void)
{
    return (sizeof(a) / sizeof(a[0]) == 4 && sizeof(b) / sizeof(b[0]) == 8) ? 0 : 1;
}
#else
#error "define BUSTER_CASE as one of 1..16"
#endif
