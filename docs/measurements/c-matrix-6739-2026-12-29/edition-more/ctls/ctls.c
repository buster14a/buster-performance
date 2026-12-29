// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C11 _Thread_local controls for #6739; compile one case with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
_Thread_local int tls = 42;
int main(void)
{
    _Static_assert(_Generic(&tls, int *: 1, default: 0), "int TLS");
    if (tls != 42)
        return 1;
    tls += 3;
    return tls == 45 ? 0 : 2;
}
#elif BUSTER_CASE == 2
_Thread_local int zero_i;
_Thread_local long zero_a[2];
int main(void)
{
    if (zero_i != 0 || zero_a[0] != 0 || zero_a[1] != 0)
        return 1;
    zero_i = 7;
    zero_a[1] = 9;
    return (zero_i == 7 && zero_a[0] == 0 && zero_a[1] == 9) ? 0 : 2;
}
#elif BUSTER_CASE == 3
static int *slot(void)
{
    static _Thread_local int n = 10;
    return &n;
}
int main(void)
{
    return (slot() == slot() && *slot() == 10) ? 0 : 1;
}
#elif BUSTER_CASE == 4
static unsigned long tick(void)
{
    static _Thread_local unsigned long count;
    return ++count;
}
int main(void)
{
    return (tick() == 1 && tick() == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 5
extern _Thread_local int shared;
_Thread_local int shared = 17;
int main(void)
{
    extern _Thread_local int shared;
    if (shared != 17)
        return 1;
    shared = 23;
    return shared == 23 ? 0 : 2;
}
#elif BUSTER_CASE == 6
_Thread_local static int hidden = 4;
static int take(void)
{
    return ++hidden;
}
int main(void)
{
    return (hidden == 4 && take() == 5 && hidden == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 7
_Thread_local int value = 8;
static int *address(void)
{
    return &value;
}
int main(void)
{
    extern _Thread_local int value;
    return (address() == &value && value == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 8
_Thread_local int x = 1;
static int inner(void)
{
    static _Thread_local int x = 5;
    return ++x;
}
int main(void)
{
    return (x == 1 && inner() == 6 && inner() == 7 && x == 1) ? 0 : 1;
}
#elif BUSTER_CASE == 9
struct pair { int a; long b; char c; };
_Thread_local struct pair tls = { 3, 4L, 'x' };
int main(void)
{
    _Static_assert(_Generic(&tls, struct pair *: 1, default: 0), "struct TLS");
    if (tls.a != 3 || tls.b != 4L || tls.c != 'x')
        return 1;
    tls.b += 6;
    return tls.b == 10L ? 0 : 2;
}
#elif BUSTER_CASE == 10
struct box { int a; long b; unsigned char c[3]; };
_Thread_local struct box tls;
int main(void)
{
    if (tls.a != 0 || tls.b != 0 || tls.c[0] != 0 || tls.c[1] != 0 || tls.c[2] != 0)
        return 1;
    tls.a = 2;
    tls.c[2] = 9;
    return (tls.b == 0 && tls.c[0] == 0 && tls.c[1] == 0 && tls.c[2] == 9) ? 0 : 2;
}
#elif BUSTER_CASE == 11
static _Thread_local int arr[4] = { 2, 4, 6, 8 };
static int *addr(void)
{
    return arr;
}
int main(void)
{
    _Static_assert(sizeof arr == 4 * sizeof(int), "array size");
    return (addr() == addr() && addr() == &arr[0] && arr[0] == 2 && arr[1] == 4 && arr[2] == 6 && arr[3] == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 12
static int target = 5;
_Thread_local int *tls_ptr;
int main(void)
{
    if (tls_ptr != 0)
        return 1;
    tls_ptr = &target;
    *tls_ptr += 3;
    return (target == 8 && tls_ptr == &target) ? 0 : 2;
}
#elif BUSTER_CASE == 13
_Thread_local const int limit = 2 + 3 * 4;
_Thread_local unsigned long long big = 1ULL << 40;
_Thread_local double ratio = 1.5;
int main(void)
{
    _Static_assert(_Generic(&limit, const int *: 1, default: 0), "const int TLS");
    _Static_assert(_Generic(&big, unsigned long long *: 1, default: 0), "ull TLS");
    return (limit == 14 && big == 1099511627776ULL && ratio == 1.5) ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    static _Thread_local int x = 1;
    _Thread_local static int y = 2;
    int *p = &x;
    int *q = &y;
    ++*p;
    return (p != q && *p == 2 && *q == 2) ? 0 : 1;
}
#elif BUSTER_CASE == 15
_Thread_local int shared = 7;
static int *address(void)
{
    return &shared;
}
int main(void)
{
    ++shared;
    return (address() == address() && address() == &shared && shared == 8) ? 0 : 1;
}
#elif BUSTER_CASE == 16
static int target = 3;
_Thread_local int *ptr = &target;
int main(void)
{
    if (ptr != &target || *ptr != 3)
        return 1;
    *ptr = 9;
    return (target == 9 && ptr == &target) ? 0 : 2;
}
#else
#error "define BUSTER_CASE to a value from 1 to 16"
#endif
