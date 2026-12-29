// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 <stdarg.h> differential cases selected with -DBUSTER_CASE=1..16.
#include <stdarg.h>

#if !defined(BUSTER_CASE)
#error "BUSTER_CASE must be defined to 1..16"
#elif BUSTER_CASE == 1
static int sum_ints(int n, ...)
{
    va_list ap; va_start(ap, n); int total = 0;
    for (int i = 0; i < n; ++i) total += va_arg(ap, int);
    va_end(ap); return total;
}
int main(void) { return sum_ints(4, 1, 2, 3, 4) != 10; }
#elif BUSTER_CASE == 2
static int mixed_ints(int n, ...)
{
    va_list ap; va_start(ap, n);
    int i = va_arg(ap, int);
    long l = va_arg(ap, long);
    unsigned long long u = va_arg(ap, unsigned long long);
    va_end(ap); return i != -3 || l != 123456789012L || u != 18446744073709551615ULL || n != 3;
}
int main(void) { return mixed_ints(3, -3, 123456789012L, 18446744073709551615ULL); }
#elif BUSTER_CASE == 3
static int promoted_chars(int n, ...)
{
    va_list ap; va_start(ap, n);
    int a = va_arg(ap, int); int b = va_arg(ap, int);
    int c = va_arg(ap, int); int d = va_arg(ap, int); int e = va_arg(ap, int);
    va_end(ap); return a != 65 || b != -7 || c != 200 || d != -300 || e != 60000 || n != 5;
}
int main(void) { return promoted_chars(5, (char)65, (signed char)-7, (unsigned char)200, (short)-300, (unsigned short)60000); }
#elif BUSTER_CASE == 4
static int promoted_float(int n, ...)
{
    va_list ap; va_start(ap, n);
    double a = va_arg(ap, double);
    double b = va_arg(ap, double);
    va_end(ap); return a != 1.5 || b != -0.125 || n != 2;
}
int main(void) { float f = 1.5f; float g = -0.125f; return promoted_float(2, f, g); }
#elif BUSTER_CASE == 5
static int check_ptrs(int n, ...)
{
    va_list ap; va_start(ap, n);
    int *ip = va_arg(ap, int *); long *lp = va_arg(ap, long *);
    const char *cp = va_arg(ap, const char *);
    va_end(ap); return n != 3 || *ip != 41 || *lp != 9 || cp[0] != 'a' || cp[2] != 'c';
}
int main(void) { int i = 41; long l = 9; const char *s = "abc"; return check_ptrs(3, &i, &l, s); }
#elif BUSTER_CASE == 6
typedef struct Pair { int a; int b; } Pair;
static int check_pair(int n, ...)
{
    va_list ap; va_start(ap, n);
    Pair p = va_arg(ap, Pair);
    Pair q = va_arg(ap, Pair);
    va_end(ap); return n != 2 || p.a != 3 || p.b != 4 || q.a != 9 || q.b != -2;
}
int main(void) { Pair p = { 3, 4 }; Pair q = { 9, -2 }; return check_pair(2, p, q); }
#elif BUSTER_CASE == 7
typedef struct Big { long a; long b; long c; } Big; _Static_assert(sizeof(Big) == 24, "LP64");
static int check_big(int n, ...)
{
    va_list ap; va_start(ap, n);
    Big v = va_arg(ap, Big);
    va_end(ap); return n != 1 || v.a != 1 || v.b != 2 || v.c != 3;
}
int main(void) { Big v = { 1, 2, 3 }; return check_big(1, v); }
#elif BUSTER_CASE == 8
static int check_long_double(int n, ...)
{
    va_list ap; va_start(ap, n);
    long double a = va_arg(ap, long double);
    long double b = va_arg(ap, long double);
    va_end(ap); return n != 2 || a != 1.5L || b != 1.0L + 1.0e-18L;
}
int main(void) { long double x = 1.0L + 1.0e-18L; return check_long_double(2, 1.5L, x); }
#elif BUSTER_CASE == 9
static int copy_partial(int n, ...)
{
    va_list ap; va_list cp; va_start(ap, n);
    int first = va_arg(ap, int); va_copy(cp, ap);
    int a = va_arg(ap, int); int b = va_arg(ap, int); int c = va_arg(ap, int);
    int d = va_arg(cp, int); int e = va_arg(cp, int); int f = va_arg(cp, int);
    va_end(cp); va_end(ap); return n != 4 || first != 11 || a != 22 || b != 33 || c != 44 || d != 22 || e != 33 || f != 44;
}
int main(void) { return copy_partial(4, 11, 22, 33, 44); }
#elif BUSTER_CASE == 10
static int restart_list(int n, ...)
{
    va_list ap; int first = 0; int second = 0; va_start(ap, n);
    for (int i = 0; i < n; ++i) first += va_arg(ap, int);
    va_end(ap); va_start(ap, n);
    for (int i = 0; i < n; ++i) second += va_arg(ap, int);
    va_end(ap); return first != 10 || second != 10 || n != 3;
}
int main(void) { return restart_list(3, 1, 3, 6); }
#elif BUSTER_CASE == 11
static int separate_lists(int n, ...)
{
    va_list a; va_list b; va_start(a, n); va_start(b, n);
    int a1 = va_arg(a, int); int b1 = va_arg(b, int);
    int a2 = va_arg(a, int); int b2 = va_arg(b, int);
    va_end(a); va_end(b); return n != 2 || a1 != 3 || a2 != 4 || b1 != 3 || b2 != 4;
}
int main(void) { return separate_lists(2, 3, 4); }
#elif BUSTER_CASE == 12
static int consume_va(va_list ap, int n)
{
    int total = 0; for (int i = 0; i < n; ++i) total += va_arg(ap, int);
    return total; }
static int forward_args(int n, ...)
{
    va_list ap; va_start(ap, n); int total = consume_va(ap, n); va_end(ap);
    return total != 15 || n != 5;
}
int main(void) { return forward_args(5, 1, 2, 3, 4, 5); }
#elif BUSTER_CASE == 13
static int stack_ints(int n, ...)
{
    va_list ap; va_start(ap, n); int total = 0;
    for (int i = 0; i < n; ++i) total += va_arg(ap, int);
    va_end(ap); return total;
}
int main(void) { return stack_ints(10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) != 55; }
#elif BUSTER_CASE == 14
static double stack_doubles(int n, ...)
{
    va_list ap; va_start(ap, n); double total = 0.0;
    for (int i = 0; i < n; ++i) total += va_arg(ap, double);
    va_end(ap); return total;
}
int main(void) { return stack_doubles(10, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0) != 55.0; }
#elif BUSTER_CASE == 15
static int mixed_abi(int base, int n, ...)
{
    va_list ap; va_start(ap, n);
    int i1 = va_arg(ap, int); double d1 = va_arg(ap, double);
    long *lp = va_arg(ap, long *); int i2 = va_arg(ap, int); double d2 = va_arg(ap, double);
    va_end(ap); return base != 5 || n != 5 || i1 != 1 || d1 != 2.5 || *lp != 7 || i2 != -3 || d2 != 4.25;
}
int main(void) { long v = 7; return mixed_abi(5, 5, 1, 2.5, &v, -3, 4.25); }
#elif BUSTER_CASE == 16
static int inner_sum(int n, ...)
{
    va_list ap; va_start(ap, n); int total = 0;
    for (int i = 0; i < n; ++i) total += va_arg(ap, int);
    va_end(ap); return total; }
static int outer_sum(int n, ...) {
    va_list ap; va_start(ap, n);
    int a = va_arg(ap, int); int b = inner_sum(2, 10, 20); int c = va_arg(ap, int);
    va_end(ap); return n != 2 || a != 1 || b != 30 || c != 2; }
int main(void) { return outer_sum(2, 1, 2); }
#else
#error "BUSTER_CASE must be in 1..16"
#endif
