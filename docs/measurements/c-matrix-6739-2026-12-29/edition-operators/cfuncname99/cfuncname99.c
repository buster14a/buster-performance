// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental ISO C99 __func__ controls (#6739): define BUSTER_CASE=1..16.

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to an integer from 1 to 16"
#elif BUSTER_CASE == 1
int main(void)
{
    const char *p = __func__;
    return !(p[0] == 'm' && p[1] == 'a' && p[2] == 'i' && p[3] == 'n' && p[4] == '\0' && sizeof(__func__) == 5);
}
#elif BUSTER_CASE == 2
static int alpha(void)
{
    return __func__[0] == 'a' && __func__[1] == 'l' && __func__[2] == 'p' && __func__[3] == 'h' && __func__[4] == 'a' && __func__[5] == '\0' && sizeof(__func__) == 6;
}
int main(void)
{
    return !(alpha() && __func__[0] == 'm' && __func__[1] == 'a' && __func__[2] == 'i' && __func__[3] == 'n' && __func__[4] == '\0' && sizeof(__func__) == 5);
}
#elif BUSTER_CASE == 3
int main(void)
{
    const char (*whole)[5] = &__func__;
    return !(sizeof(whole) == sizeof(void *) && sizeof(*whole) == 5 && (*whole)[0] == 'm' && (*whole)[1] == 'a' && (*whole)[2] == 'i' && (*whole)[3] == 'n' && (*whole)[4] == '\0');
}
#elif BUSTER_CASE == 4
static const char *owner(void)
{
    return __func__;
}
int main(void)
{
    const char *a = owner(), *b = owner();
    return !(a == b && a[0] == 'o' && a[1] == 'w' && a[2] == 'n' && a[3] == 'e' && a[4] == 'r' && a[5] == '\0' && sizeof(__func__) == 5);
}
#elif BUSTER_CASE == 5
int main(void)
{
    const char *a = __func__, *b = &__func__[0];
    const char (*whole)[5] = &__func__;
    return !(a == b && a == __func__ && (const void *)whole == (const void *)a && __func__[sizeof(__func__) - 1] == '\0');
}
#elif BUSTER_CASE == 6
static int scope_b(void)
{
    return __func__[0] == 's' && __func__[1] == 'c' && __func__[2] == 'o' && __func__[3] == 'p' && __func__[4] == 'e' && __func__[5] == '_' && __func__[6] == 'b' && __func__[7] == '\0' && sizeof(__func__) == 8;
}
int main(void)
{
    return !(scope_b() && __func__[0] == 'm' && __func__[1] == 'a' && __func__[2] == 'i' && __func__[3] == 'n' && __func__[4] == '\0' && sizeof(__func__) == 5);
}
#elif BUSTER_CASE == 7
int main(void)
{
    const char *outer = __func__, *inner = 0;
    { { inner = __func__; } }
    return !(outer == inner && inner[0] == 'm' && inner[1] == 'a' && inner[2] == 'i' && inner[3] == 'n' && inner[4] == '\0' && sizeof(__func__) == 5);
}
#elif BUSTER_CASE == 8
#define CURRENT __func__
#define FIRST() CURRENT[0]
int main(void)
{
    const char *p = CURRENT;
    return !(FIRST() == 'm' && p == __func__ && p[0] == 'm' && p[1] == 'a' && p[2] == 'i' && p[3] == 'n' && p[4] == '\0' && sizeof(CURRENT) == 5);
}
#elif BUSTER_CASE == 9
#define SELF __func__
static const char *named(void) { return SELF; }
int main(void)
{
    const char *p = named();
    return !(p[0] == 'n' && p[1] == 'a' && p[2] == 'm' && p[3] == 'e' && p[4] == 'd' && p[5] == '\0' && SELF[0] == 'm' && SELF[3] == 'n' && SELF[4] == '\0' && sizeof(SELF) == 5);
}
#elif BUSTER_CASE == 10
static const char *saved(void)
{
    static const char *const p = __func__;
    return p;
}
int main(void)
{
    return !(saved() == saved() && saved()[0] == 's' && saved()[1] == 'a' && saved()[2] == 'v' && saved()[3] == 'e' && saved()[4] == 'd' && saved()[5] == '\0');
}
#elif BUSTER_CASE == 11
int main(void)
{
    enum { N = (int)sizeof(__func__) };
    char lens[N];
    const char *p = __func__;
    return !(N == 5 && sizeof(lens) == sizeof(__func__) && p[0] == 'm' && p[1] == 'a' && p[2] == 'i' && p[3] == 'n' && p[4] == '\0');
}
#elif BUSTER_CASE == 12
int main(void)
{
    const char *p = __func__, *q = "main";
    int i = 0;
    while (p[i] != '\0' && p[i] == q[i]) ++i;
    return !(p[i] == '\0' && q[i] == '\0' && i == 4 && sizeof(__func__) == sizeof("main"));
}
#elif BUSTER_CASE == 13
static int abcdefghijklmnopqrst(void)
{
    return sizeof(__func__) == 21 && __func__[0] == 'a' && __func__[10] == 'k' && __func__[19] == 't' && __func__[20] == '\0';
}
int main(void)
{
    return !(abcdefghijklmnopqrst() && sizeof(__func__) == 5 && __func__[0] == 'm' && __func__[4] == '\0');
}
#elif BUSTER_CASE == 14
static int is_name(const char *p, int n)
{
    return n == 5 && p[0] == 'm' && p[1] == 'a' && p[2] == 'i' && p[3] == 'n' && p[4] == '\0';
}
int main(void)
{
    return !is_name(1 ? __func__ : "other", (int)sizeof(__func__));
}
#elif BUSTER_CASE == 15
static int tail(void)
{
    const char *p = __func__ + 1;
    return p[0] == 'a' && p[1] == 'i' && p[2] == 'l' && p[3] == '\0' && sizeof(__func__) == 5;
}
int main(void)
{
    return !(tail() && __func__[sizeof(__func__) - 1] == '\0' && sizeof(&__func__) == sizeof(void *));
}
#elif BUSTER_CASE == 16
static int recurse(int n)
{
    const char *p = __func__;
    return n == 0 ? (p[0] == 'r' && p[1] == 'e' && p[2] == 'c' && p[3] == 'u' && p[4] == 'r' && p[5] == 's' && p[6] == 'e' && p[7] == '\0') : recurse(n - 1) && p == __func__ && sizeof(__func__) == 8;
}
int main(void)
{
    return !(recurse(3) && sizeof(__func__) == 5 && __func__[0] == 'm' && __func__[4] == '\0');
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
