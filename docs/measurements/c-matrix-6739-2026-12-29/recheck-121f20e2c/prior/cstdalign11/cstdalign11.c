// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
//
// ISO C11 <stdalign.h>, <stdnoreturn.h>, and <stdbool.h> controls for #6739.
// Compile with -DBUSTER_CASE=1..16; each case returns 0 only when it works.

#if BUSTER_CASE == 1
#include <stdalign.h>
#include <stdalign.h>
#if !defined(alignas) || !defined(alignof) || !defined(__alignas_is_defined) || !defined(__alignof_is_defined)
#error "stdalign.h must define its four macros"
#endif
#if __alignas_is_defined != 1 || __alignof_is_defined != 1
#error "stdalign.h integer macros must expand to 1"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 2
#include <stdalign.h>
_Static_assert(alignof(char) == _Alignof(char), "char alignof mismatch");
_Static_assert(alignof(int) == _Alignof(int), "int alignof mismatch");
_Static_assert(alignof(double) == _Alignof(double), "double alignof mismatch");
_Static_assert(alignof(void *) == _Alignof(void *), "pointer alignof mismatch");
int main(void)
{
    return alignof(long double) != _Alignof(long double);
}
#elif BUSTER_CASE == 3
#include <stdalign.h>
struct Record {
    double value;
};
_Static_assert(alignof(struct Record) == _Alignof(struct Record), "struct alignof mismatch");
_Static_assert(alignof(char[7]) == _Alignof(char[7]), "array alignof mismatch");
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 4
#include <stdalign.h>
#include <stdint.h>
alignas(4) static char a;
alignas(16) static char b;
alignas(64) static char c;
int main(void)
{
    return (uintptr_t)&a % 4 != 0 || (uintptr_t)&b % 16 != 0 || (uintptr_t)&c % 64 != 0;
}
#elif BUSTER_CASE == 5
#include <stdalign.h>
#include <stdint.h>
int main(void)
{
    alignas(2) char a;
    alignas(8) char b;
    alignas(32) char c;
    return (uintptr_t)&a % 2 != 0 || (uintptr_t)&b % 8 != 0 || (uintptr_t)&c % 32 != 0;
}
#elif BUSTER_CASE == 6
#include <stdalign.h>
#include <stdint.h>
alignas(double) static char aligned_to_double;
int main(void)
{
    return (uintptr_t)&aligned_to_double % alignof(double) != 0
        || alignof(double) != _Alignof(double);
}
#elif BUSTER_CASE == 7
#include <stdalign.h>
#include <stdint.h>
struct Packet {
    char tag;
    alignas(32) char payload;
};
int main(void)
{
    struct Packet packet;
    return (uintptr_t)&packet.payload % 32 != 0 || alignof(struct Packet) < 32;
}
#elif BUSTER_CASE == 8
#include <stdnoreturn.h>
#include <stdnoreturn.h>
#if !defined(noreturn)
#error "stdnoreturn.h must define noreturn"
#endif
noreturn void stop(void);
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 9
#include <stdnoreturn.h>
static noreturn void stop(void)
{
    for (;;) {
    }
}
int main(void)
{
    void (*function)(void) = stop;
    return function == 0;
}
#elif BUSTER_CASE == 10
#include <stdbool.h>
#include <stdbool.h>
#if !defined(bool) || !defined(true) || !defined(false) || !defined(__bool_true_false_are_defined)
#error "stdbool.h must define its four macros"
#endif
#if true != 1 || false != 0 || __bool_true_false_are_defined != 1
#error "stdbool.h integer macros must have their specified values"
#endif
int main(void)
{
    return 0;
}
#elif BUSTER_CASE == 11
#include <stdbool.h>
int main(void)
{
    bool value = true;
    int is_bool = _Generic(value, _Bool: 1, default: 0);
    return value != 1 || is_bool != 1;
}
#elif BUSTER_CASE == 12
#include <stdbool.h>
int main(void)
{
    int true_is_int = _Generic((true), int: 1, default: 0);
    int false_is_int = _Generic((false), int: 1, default: 0);
    return true_is_int != 1 || false_is_int != 1 || true != 1 || false != 0;
}
#elif BUSTER_CASE == 13
#include <stdbool.h>
int main(void)
{
    bool zero = 0;
    bool positive = 2;
    bool negative = -1;
    return zero || positive != 1 || negative != 1;
}
#elif BUSTER_CASE == 14
#include <stdbool.h>
#undef bool
#define bool int
int main(void)
{
    bool value = 123;
    return value != 123 || _Generic(value, int: 0, default: 1);
}
#elif BUSTER_CASE == 15
#include <stdbool.h>
#undef true
#define true 7
int main(void)
{
    bool value = true;
    return true != 7 || value != 1 || _Generic((true), int: 0, default: 1);
}
#elif BUSTER_CASE == 16
#include <stdbool.h>
#undef false
#define false 9
int main(void)
{
    bool value = false;
    return false != 9 || value != 1 || _Generic((false), int: 0, default: 1);
}
#else
#error "define BUSTER_CASE to an integer from 1 through 16"
#endif
