// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.

// Independent C99 type-qualifier controls for #6739, selected by -DBUSTER_CASE=1..16.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to a value in 1..16"
#elif BUSTER_CASE == 1
int main(void)
{
    int value = 7;
    const int *view = &value;
    value = 11;
    return (*view == 11 && view == &value) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int value = 9;
    volatile int *view = &value;
    int next = *view + 2;
    *view = next;
    return (value == 11 && *view == 11) ? 0 : 1;
}
#elif BUSTER_CASE == 3
struct Item { const int id; int count; };
int main(void)
{
    struct Item item = { 7, 1 };
    item.count = 4;
    return (item.id == 7 && item.count == 4) ? 0 : 1;
}
#elif BUSTER_CASE == 4
struct Counter { int total; volatile int step; };
int main(void)
{
    struct Counter c = { 2, 5 };
    volatile int *p = &c.step;
    *p = 8;
    int total = c.total + *p;
    c.total = total;
    return (c.total == 10 && c.step == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int value = 3;
    const int *p1 = &value;
    const int * const * const p2 = &p1;
    const int * const * const *p3 = &p2;
    value = 8;
    return (***p3 == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 6
static int add2(int * restrict dst, const int * restrict a, const int * restrict b)
{
    dst[0] = a[0] + b[0];
    dst[1] = a[1] + b[1];
    return dst[0] + dst[1];
}
int main(void)
{
    int out[2] = { 0, 0 };
    const int a[2] = { 1, 2 }, b[2] = { 4, 5 };
    return (add2(out, a, b) == 12 && out[1] == 7) ? 0 : 1;
}
#elif BUSTER_CASE == 7
static void copy2(int dst[restrict 2], const int src[restrict static 2])
{
    dst[0] = src[0];
    dst[1] = src[1];
}
int main(void)
{
    int dst[2] = { 0, 0 }, src[2] = { 6, 8 };
    copy2(dst, src);
    return (dst[0] == 6 && dst[1] == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 8
static int read_state(const volatile void *p)
{
    return *(const volatile int *)p;
}
int main(void)
{
    int state = 4;
    const volatile void *view = &state;
    state = 13;
    return (read_state(view) == 13) ? 0 : 1;
}
#elif BUSTER_CASE == 9
typedef int Triple[3];
int main(void)
{
    Triple values = { 2, 4, 6 };
    const Triple view = { 3, 5, 7 };
    const Triple *p = &view;
    values[1] = 9;
    return (values[0] + values[1] + values[2] == 17 && (*p)[1] == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 10
typedef struct Record { const int id; volatile int count; } Record;
int main(void)
{
    Record rec = { 7, 1 };
    rec.count = 5;
    volatile int *vp = &rec.count;
    return (rec.id == 7 && *vp == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    const int values[3] = { 4, 6, 8 };
    const int (*p)[3] = &values;
    return ((*p)[0] == 4 && (*p)[2] == 8 && p == &values) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int store_first(int * const dst, const int *src)
{
    *dst = *src + 1;
    return *dst;
}
int main(void)
{
    int dst[1] = { 0 }, src[1] = { 6 };
    return (store_first(dst, src) == 7 && dst[0] == 7) ? 0 : 1;
}
#elif BUSTER_CASE == 13
typedef int *IntPtr;
int main(void)
{
    int value = 5;
    const IntPtr p = &value;
    *p = 9;
    return (value == 9 && p == &value) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    volatile int values[3] = { 1, 2, 3 };
    volatile int *p = values;
    p[2] = p[0] + p[1];
    return (values[0] == 1 && values[2] == 3) ? 0 : 1;
}
#elif BUSTER_CASE == 15
struct Limits { const int bound[2]; int total; };
int main(void)
{
    struct Limits lim = { { 3, 5 }, 1 };
    lim.total = lim.bound[0] + lim.bound[1];
    return (lim.total == 8 && lim.bound[1] == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 16
typedef struct Link { int * const target; int value; } Link;
int main(void)
{
    int target = 2;
    Link link = { &target, 3 };
    *link.target = link.value + 4;
    return (target == 7 && *link.target == 7) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
