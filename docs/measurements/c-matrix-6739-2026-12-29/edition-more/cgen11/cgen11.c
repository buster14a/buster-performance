// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C11 _Generic controls; compile with -DBUSTER_CASE=1..16 for Linux x86-64 LP64.

#if BUSTER_CASE == 1
int main(void)
{
    int a = _Generic((signed)0, int: 0, unsigned int: 1, default: 2);
    int b = _Generic((signed short int)0, short: 0, int: 1, default: 2);
    int c = _Generic((unsigned long long)0, unsigned long long: 0, unsigned long: 1, default: 2);
    return (a != 0) || (b != 0) || (c != 0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    int a = _Generic((_Bool)0, _Bool: 0, char: 1, default: 2);
    int b = _Generic((char)0, char: 0, signed char: 1, unsigned char: 2, default: 3);
    int c = _Generic((double)0, double: 0, float: 1, long double: 2, default: 3);
    return (a != 0) || (b != 0) || (c != 0);
}
#elif BUSTER_CASE == 3
typedef unsigned long Word;
typedef Word Size;
int main(void)
{
    Size n = 0;
    Size *p = &n;
    int a = _Generic((Size)0, unsigned long: 0, unsigned int: 1, default: 2);
    int b = _Generic(p, unsigned long *: 0, unsigned int *: 1, default: 2);
    return (a != 0) || (b != 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    int a = _Generic(_Generic((int)0, int: (char)0, default: 0.0), char: 0, double: 1, default: 2);
    int b = _Generic((long)0, int: 1, default: _Generic((short)0, short: 0, default: 2));
    int c = _Generic((double)0, double: _Generic(0L, int: 1, long: 0), default: 2);
    return (a != 0) || (b != 0) || (c != 0);
}
#elif BUSTER_CASE == 5
int main(void)
{
    int v = 0;
    const int * const cp = &v;
    volatile int * volatile vp = &v;
    int a = _Generic(&cp, const int **: 1, const int * const *: 0, default: 2);
    int b = _Generic(&vp, volatile int **: 1, volatile int * volatile *: 0, default: 2);
    return (a != 0) || (b != 0);
}
#elif BUSTER_CASE == 6
enum Mode
{
    MODE_ZERO = 0,
    MODE_ONE = 1
};
int main(void)
{
    return _Generic((enum Mode)MODE_ONE, unsigned int: 0, int: 1, long: 2, default: 3);
}
#elif BUSTER_CASE == 7
enum Sign
{
    SIGN_NEG = -1,
    SIGN_ZERO = 0
};
int main(void)
{
    return _Generic((enum Sign)SIGN_NEG, int: 0, unsigned int: 1, long: 2, default: 3);
}
#elif BUSTER_CASE == 8
enum Color
{
    COLOR_RED = 0
};
int main(void)
{
    enum Color color = COLOR_RED;
    return _Generic(&color, unsigned int *: 0, int *: 1, default: 2);
}
#elif BUSTER_CASE == 9
struct Record { int value; };
union Cell { int value; };
int main(void)
{
    struct Record record = { 0 };
    union Cell cell = { 0 };
    int a = _Generic(&record, struct Record *: 0, union Cell *: 1, default: 2);
    int b = _Generic(&cell, union Cell *: 0, struct Record *: 1, default: 2);
    return (a != 0) || (b != 0);
}
#elif BUSTER_CASE == 10
int main(void)
{
    int a[3] = { 0 };
    int b[4] = { 0 };
    int x = _Generic(&a, int (*)[3]: 0, int (*)[4]: 1, default: 2);
    int y = _Generic(&b, int (*)[4]: 0, int (*)[3]: 1, default: 2);
    return (x != 0) || (y != 0);
}
#elif BUSTER_CASE == 11
int main(void)
{
    int (*a)(int) = 0;
    long (*b)(long) = 0;
    int x = _Generic(a, int (*)(int): 0, long (*)(long): 1, default: 2);
    int y = _Generic(b, long (*)(long): 0, int (*)(int): 1, default: 2);
    return (x != 0) || (y != 0);
}
#elif BUSTER_CASE == 12
int main(void)
{
    int value = 0;
    int *ip = &value;
    const void *cv = &value;
    int a = _Generic(ip, int *: 0, void *: 1, default: 2);
    int b = _Generic(cv, const void *: 0, const int *: 1, void *: 2, default: 3);
    return (a != 0) || (b != 0);
}
#elif BUSTER_CASE == 13
static char *select_pointer(void)
{
    return (char *)0;
}
int main(void)
{
    return _Generic(select_pointer(), char *: 0, const char *: 1, int *: 2, default: 3);
}
#elif BUSTER_CASE == 14
static int target;
static int *target_address(void)
{
    return &target;
}
int main(void)
{
    int *p = _Generic((char)0, char: target_address(), default: (int *)0);
    return (p == &target) ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    int calls = 0;
    int selected = _Generic(calls++, int: 0, default: 1);
    return (selected == 0 && calls == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    int calls = 0;
    int chosen = _Generic((short)0, short: ++calls, default: 0);
    int other = _Generic((short)0, int: ++calls, default: 0);
    return (chosen == 1 && other == 0 && calls == 1) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
