// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Positive C23 stdarg controls, selected by -DBUSTER_CASE=1..16;
// each exits 0 on success and BUSTER_CASE (a positive code) on mismatch.
#include <stdarg.h>

#ifndef BUSTER_CASE
#define BUSTER_CASE 1
#endif

#if BUSTER_CASE == 1
static int bust_empty(...)
{
    va_list ap;
    va_start(ap);
    va_end(ap);
    return 0;
}
#define BUSTER_RUN() bust_empty()
#elif BUSTER_CASE == 2
static int bust_mixed_no_named(...)
{
    va_list ap;
    va_start(ap);
    int a = va_arg(ap, int);
    double b = va_arg(ap, double);
    int c = va_arg(ap, int);
    va_end(ap);
    return a == -3 && b == 2.5 && c == 17 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_mixed_no_named(-3, 2.5, 17)
#elif BUSTER_CASE == 3
// More arguments than either register save area holds.
static int bust_many_no_named(...)
{
    va_list ap;
    int sum = 0;
    double total = 0.0;
    va_start(ap);
    for (int i = 0; i < 8; i += 1)
    {
        sum += va_arg(ap, int);
    }
    for (int i = 0; i < 9; i += 1)
    {
        total += va_arg(ap, double);
    }
    va_end(ap);
    return sum == 36 && total == 40.5 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_many_no_named(1, 2, 3, 4, 5, 6, 7, 8, 0.5, 1.5, 2.5, 3.5, 4.5, 5.5, 6.5, 7.5, 8.5)
#elif BUSTER_CASE == 4
static int bust_named_one_arg(int count, ...)
{
    va_list ap;
    va_start(ap);
    int a = va_arg(ap, int);
    int b = va_arg(ap, int);
    int c = va_arg(ap, int);
    va_end(ap);
    return count == 3 && a == 7 && b == 8 && c == 9 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_named_one_arg(3, 7, 8, 9)
#elif BUSTER_CASE == 5
// One-argument va_start with a char named parameter.
static int bust_char_last(char tag, ...)
{
    va_list ap;
    va_start(ap);
    int a = va_arg(ap, int);
    double b = va_arg(ap, double);
    va_end(ap);
    return tag == 'k' && a == 42 && b == 1.25 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_char_last('k', 42, 1.25)
#elif BUSTER_CASE == 6
// One-argument va_start with an array parameter name.
static int bust_values[2] = { 5, 8 };
static int bust_array_last(int values[], ...)
{
    va_list ap;
    va_start(ap);
    int a = va_arg(ap, int);
    int b = va_arg(ap, int);
    va_end(ap);
    return values[0] == 5 && values[1] == 8 && a == -1 && b == 9 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_array_last(bust_values, -1, 9)
#elif BUSTER_CASE == 7
static int bust_two_arg(int first, int last, ...)
{
    va_list ap;
    va_start(ap, last);
    int a = va_arg(ap, int);
    double b = va_arg(ap, double);
    va_end(ap);
    return first == 1 && last == 2 && a == 3 && b == 5.5 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_two_arg(1, 2, 3, 5.5)
#elif BUSTER_CASE == 8
static int bust_named_empty(int last, ...)
{
    va_list ap;
    va_start(ap, last);
    va_end(ap);
    return last == 77 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_named_empty(77)
#elif BUSTER_CASE == 9
static int bust_promote_int(int marker, ...)
{
    va_list ap;
    va_start(ap, marker);
    int a = va_arg(ap, int);
    int b = va_arg(ap, int);
    int c = va_arg(ap, int);
    int d = va_arg(ap, int);
    int e = va_arg(ap, int);
    va_end(ap);
    return marker == 9 && a == -7 && b == 250 && c == -1234 && d == 60000 && e == 1 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_promote_int(9, (signed char)-7, (unsigned char)250, (short)-1234, (unsigned short)60000, (_Bool)1)
#elif BUSTER_CASE == 10
static int bust_promote_double(int marker, ...)
{
    va_list ap;
    va_start(ap, marker);
    double a = va_arg(ap, double);
    double b = va_arg(ap, double);
    double c = va_arg(ap, double);
    va_end(ap);
    return marker == 11 && a == -3.25 && b == 0.5 && c == 128.0 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_promote_double(11, (float)-3.25, (float)0.5, (float)128.0)
#elif BUSTER_CASE == 11
static int bust_ints[2] = { 11, 22 };
static const char *bust_text = "ok";
static int bust_raw = 7;
static int bust_pointers(int marker, ...)
{
    va_list ap;
    va_start(ap, marker);
    int *ints = va_arg(ap, int *);
    const char *text = va_arg(ap, const char *);
    void *raw = va_arg(ap, void *);
    va_end(ap);
    return marker == 13 && ints != 0 && text != 0 && raw != 0 && ints == bust_ints && text == bust_text && raw == (void *)&bust_raw && ints[0] == 11 && ints[1] == 22 && text[0] == 'o' && text[1] == 'k' && text[2] == '\0' && *(int *)raw == 7 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_pointers(13, bust_ints, bust_text, (void *)&bust_raw)
#elif BUSTER_CASE == 12
typedef struct Big Big;
struct Big
{
    long a;
    long b;
    long c;
};
typedef union Bits Bits;
union Bits
{
    long value;
    int small;
};
static Big bust_big = { 100000L, -200000L, 300000L };
static Bits bust_bits = { 305419896L };
static int bust_aggregates(int marker, ...)
{
    va_list ap;
    va_start(ap, marker);
    Big big = va_arg(ap, Big);
    Bits bits = va_arg(ap, Bits);
    va_end(ap);
    return marker == 15 && big.a == 100000L && big.b == -200000L && big.c == 300000L && bits.value == 305419896L ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_aggregates(15, bust_big, bust_bits)
#elif BUSTER_CASE == 13
static int bust_copy_start(int marker, ...)
{
    va_list ap;
    va_list copy;
    va_start(ap, marker);
    va_copy(copy, ap);
    int a1 = va_arg(ap, int);
    double b1 = va_arg(ap, double);
    int a2 = va_arg(copy, int);
    double b2 = va_arg(copy, double);
    va_end(copy);
    va_end(ap);
    return marker == 17 && a1 == 6 && b1 == 2.75 && a2 == 6 && b2 == 2.75 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_copy_start(17, 6, 2.75)
#elif BUSTER_CASE == 14
static int bust_copy_mid(int marker, ...)
{
    va_list ap;
    va_list copy;
    va_start(ap, marker);
    int first = va_arg(ap, int);
    va_copy(copy, ap);
    int second = va_arg(ap, int);
    int copy_second = va_arg(copy, int);
    va_end(copy);
    va_end(ap);
    return marker == 19 && first == 1 && second == 2 && copy_second == 2 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_copy_mid(19, 1, 2)
#elif BUSTER_CASE == 15
static int bust_restart(int count, ...)
{
    va_list ap;
    va_start(ap, count);
    int a = va_arg(ap, int);
    int b = va_arg(ap, int);
    va_end(ap);
    va_start(ap);
    int c = va_arg(ap, int);
    int d = va_arg(ap, int);
    va_end(ap);
    return count == 2 && a == 3 && b == 4 && c == 3 && d == 4 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_restart(2, 3, 4)
#elif BUSTER_CASE == 16
typedef struct Point Point;
struct Point
{
    int x;
    int y;
};
static int bust_seed = 21;
static Point bust_point = { 4, 5 };
static int bust_ptr_agg(...)
{
    va_list ap;
    va_start(ap);
    int *ptr = va_arg(ap, int *);
    Point point = va_arg(ap, Point);
    va_end(ap);
    return ptr != 0 && *ptr == 21 && point.x == 4 && point.y == 5 ? 0 : BUSTER_CASE;
}
#define BUSTER_RUN() bust_ptr_agg(&bust_seed, bust_point)
#endif

int main(void)
{
    return BUSTER_RUN();
}
