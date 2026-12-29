// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C11 _Alignas/_Alignof controls for -DBUSTER_CASE=1..16.
#include <stdint.h>

#if BUSTER_CASE == 1
_Alignas(1) static char obj;

int main(void)
{
    _Static_assert(_Alignof(char) == 1 && _Alignof(char[4]) == 1,
                   "char and char array alignment");
    return ((uintptr_t)&obj % 1u) != 0;
}
#elif BUSTER_CASE == 2
_Alignas(2) static char obj[3];

int main(void)
{
    _Static_assert(_Alignof(char[3]) == _Alignof(char), "array alignment");
    return ((uintptr_t)&obj % 2u) != 0;
}
#elif BUSTER_CASE == 3
int main(void)
{
    _Alignas(4) char obj[2] = {0};

    _Static_assert(_Alignof(char[2]) == 1, "array alignment");
    return ((uintptr_t)&obj % 4u) != 0;
}
#elif BUSTER_CASE == 4
_Alignas(8) static int obj = 7;

int main(void)
{
    _Static_assert(_Alignof(int) >= 1, "int alignment");
    return _Generic(&obj, int *: 0, default: 1) ||
           ((uintptr_t)&obj % 8u) != 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    _Alignas(16) char obj[3] = {1, 2, 3};

    _Static_assert(_Alignof(char[3]) == _Alignof(char), "array alignment");
    return ((uintptr_t)&obj % 16u) != 0;
}
#elif BUSTER_CASE == 6
int main(void)
{
    _Alignas(32) int obj = 42;

    return ((uintptr_t)&obj % 32u) != 0;
}
#elif BUSTER_CASE == 7
int main(void)
{
    _Alignas(64) unsigned char obj = 9;

    return ((uintptr_t)&obj % 64u) != 0;
}
#elif BUSTER_CASE == 8
_Alignas(32) static const long obj = 123;

int main(void)
{
    _Static_assert(_Alignof(const long) == _Alignof(long), "const alignment");
    return ((uintptr_t)&obj % 32u) != 0;
}
#elif BUSTER_CASE == 9
int main(void)
{
    _Alignas(16) const double obj = 2.5;

    _Static_assert(_Alignof(const double) == _Alignof(double), "const alignment");
    return ((uintptr_t)&obj % 16u) != 0;
}
#elif BUSTER_CASE == 10
struct S { _Alignas(32) char f; };
_Alignas(64) static struct S obj = {1};

int main(void)
{
    _Static_assert(_Alignof(struct S) >= 32, "field alignment");
    return ((uintptr_t)&obj % 64u) != 0 ||
           ((uintptr_t)&obj.f % 32u) != 0;
}
#elif BUSTER_CASE == 11
struct S { char c; _Alignas(8) char a; _Alignas(16) char b; _Alignas(32) char d; };
int main(void)
{
    struct S obj = {0};
    _Static_assert(_Alignof(struct S) >= 32, "member alignment");
    return ((uintptr_t)&obj % _Alignof(struct S)) != 0 ||
           ((uintptr_t)&obj.a % 8u) != 0 || ((uintptr_t)&obj.b % 16u) != 0 ||
           ((uintptr_t)&obj.d % 32u) != 0;
}
#elif BUSTER_CASE == 12
_Alignas(long) static char obj;

int main(void)
{
    _Alignas(double) char local = 0;
    _Static_assert(_Alignof(long) >= 1 && _Alignof(double) >= 1, "alignment");
    return ((uintptr_t)&obj % _Alignof(long)) != 0 ||
           ((uintptr_t)&local % _Alignof(double)) != 0;
}
#elif BUSTER_CASE == 13
struct Pair { double d; long l; };
struct S { char c; _Alignas(struct Pair) char f; };
int main(void)
{
    struct S obj = {0};
    _Static_assert(_Alignof(struct Pair) >= _Alignof(double) && _Alignof(struct S) >= _Alignof(struct Pair), "align");
    return ((uintptr_t)&obj % _Alignof(struct S)) != 0 ||
           ((uintptr_t)&obj.f % _Alignof(struct Pair)) != 0;
}
#elif BUSTER_CASE == 14
_Alignas(0) static int obj;

int main(void)
{
    _Alignas(0) int local = 1;
    _Static_assert(_Alignof(int) >= 1, "int alignment");
    return ((uintptr_t)&obj % _Alignof(int)) != 0 ||
           ((uintptr_t)&local % _Alignof(int)) != 0;
}
#elif BUSTER_CASE == 15
struct S { char c; _Alignas(0) int f; };
int main(void)
{
    const struct S obj = {1, 2};
    _Static_assert(_Alignof(const struct S) == _Alignof(struct S) &&
                   _Alignof(struct S) >= _Alignof(int), "const struct");
    return ((uintptr_t)&obj % _Alignof(struct S)) != 0 ||
           ((uintptr_t)&obj.f % _Alignof(int)) != 0;
}
#elif BUSTER_CASE == 16
_Alignas(4 * 8) static char obj;

int main(void)
{
    _Alignas(_Alignof(long)) char local = 0;
    _Static_assert(_Alignof(long) >= 1, "long alignment");
    return ((uintptr_t)&obj % 32u) != 0 ||
           ((uintptr_t)&local % _Alignof(long)) != 0;
}
#else
#error "BUSTER_CASE must be an integer from 1 through 16"
#endif
