// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#include <stddef.h>

#if BUSTER_CASE == 1
_Static_assert(_Alignof(_Bool) == 1 && _Alignof(char) == 1 && _Alignof(short) == 2, "small types");
_Static_assert(_Alignof(int) == 4 && _Alignof(long) == 8 && _Alignof(void *) == 8, "word types");
_Static_assert(_Alignof(float) == 4 && _Alignof(double) == 8, "fp types");
_Static_assert(_Alignof(long double) == 16 && _Alignof(max_align_t) == 16, "wide types");
int main(void)
{
    return (_Alignof(_Bool) != 1) | (_Alignof(int) != 4) | (_Alignof(long double) != 16);
}
#elif BUSTER_CASE == 2
struct Mixed { char c; double d; };
union Small { char c; short s; };
_Static_assert(_Alignof(int[7]) == _Alignof(int) && _Alignof(const int) == _Alignof(int), "array/qualified align");
_Static_assert(_Alignof(volatile double) == _Alignof(double) && _Alignof(char *) == _Alignof(void *), "qualified/pointer align");
_Static_assert(_Alignof(struct Mixed) == _Alignof(double) && _Alignof(union Small) == _Alignof(short) && _Alignof(struct Mixed[2]) == 8, "struct/union/array align");
int main(void)
{
    return _Alignof(int[5][3]) != _Alignof(int) || _Alignof(union Small[4]) != 2;
}
#elif BUSTER_CASE == 3
_Alignas(16) static char global_buf[3] = { 1, 2, 3 };
int main(void)
{
    _Alignas(16) char local_buf[5] = { 4, 5, 6, 7, 8 };
    int fail = ((unsigned long)&global_buf % 16) != 0;
    fail |= ((unsigned long)&local_buf % 16) != 0;
    fail |= sizeof global_buf != 3 || sizeof local_buf != 5 || local_buf[4] != 8;
    return fail;
}
#elif BUSTER_CASE == 4
struct ZeroType { char a; _Alignas(0) char b; _Alignas(double) char c; };
_Static_assert(offsetof(struct ZeroType, b) == 1, "zero alignment");
_Static_assert(offsetof(struct ZeroType, c) == 8 && sizeof(struct ZeroType) == 16, "type alignment");
int main(void)
{
    struct ZeroType z = { 0 };
    return _Alignof(struct ZeroType) != 8 || ((unsigned long)&z.c % _Alignof(double)) != 0;
}
#elif BUSTER_CASE == 5
struct Padded { char a; _Alignas(8) char b; char c; };
_Static_assert(offsetof(struct Padded, a) == 0 && offsetof(struct Padded, b) == 8, "head padding");
_Static_assert(offsetof(struct Padded, c) == 9 && sizeof(struct Padded) == 16, "tail padding");
int main(void)
{
    struct Padded p = { 1, 2, 3 };
    return _Alignof(struct Padded) != 8 || ((unsigned long)&p.b % 8) != 0 || p.a != 1 || p.b != 2 || p.c != 3;
}
#elif BUSTER_CASE == 6
struct Inner { char c; _Alignas(8) int x; };
struct Outer { char tag; struct Inner in; char tail; };
_Static_assert(offsetof(struct Inner, x) == 8 && sizeof(struct Inner) == 16 && offsetof(struct Outer, in) == 8, "inner/outer offsets");
_Static_assert(offsetof(struct Outer, tail) == 24 && sizeof(struct Outer) == 32 && _Alignof(struct Outer) == 8, "outer layout");
int main(void)
{
    struct Outer o = { 0 };
    return ((unsigned long)&o.in.x % 8) != 0 || _Alignof(struct Outer) != 8;
}
#elif BUSTER_CASE == 7
struct Cell { _Alignas(16) int v; char c; };
_Static_assert(sizeof(struct Cell) == 16 && _Alignof(struct Cell) == 16, "cell layout");
_Static_assert(_Alignof(struct Cell[3]) == 16 && sizeof(struct Cell[3]) == 48, "cell array");
int main(void)
{
    struct Cell cells[3] = { { 1, 2 }, { 3, 4 }, { 5, 6 } };
    return ((unsigned long)&cells[0] % 16) != 0 || ((unsigned long)&cells[2] % 16) != 0 || cells[1].v != 3;
}
#elif BUSTER_CASE == 8
union Word { char bytes[4]; _Alignas(16) int value; };
_Static_assert(offsetof(union Word, bytes) == 0 && offsetof(union Word, value) == 0, "union offsets");
_Static_assert(sizeof(union Word) == 16 && _Alignof(union Word) == 16, "union layout");
int main(void)
{
    union Word w;
    w.value = 0x1234;
    return ((unsigned long)&w % 16) != 0 || w.value != 0x1234 || sizeof(w.bytes) != 4;
}
#elif BUSTER_CASE == 9
_Alignas(8) _Alignas(8) static int g_repeated;
struct Twice { char c; _Alignas(double) _Alignas(8) int x; };
_Static_assert(offsetof(struct Twice, x) == 8 && sizeof(struct Twice) == 16, "member repeat");
int main(void)
{
    _Alignas(8) _Alignas(8) int local = 3;
    return ((unsigned long)&g_repeated % 8) != 0 || ((unsigned long)&local % 8) != 0 || local != 3;
}
#elif BUSTER_CASE == 10
static _Alignas(16) char first[3], second[5];
extern _Alignas(8) int shared;
_Alignas(8) int shared = 7;
int main(void)
{
    char _Alignas(16) local[2] = { 1, 2 };
    return ((unsigned long)&first % 16) != 0 || ((unsigned long)&second % 16) != 0 || ((unsigned long)&shared % 8) != 0 || ((unsigned long)&local % 16) != 0 || shared != 7 || local[1] != 2 || sizeof second != 5;
}
#elif BUSTER_CASE == 11
enum Aligns { A_DOUBLE = _Alignof(double), A_INT = _Alignof(int) };
_Static_assert(A_DOUBLE == 8 && A_INT == 4, "enum align constants");
_Alignas(2 * _Alignof(double)) char slot[2];
int dims[_Alignof(int)];
int main(void)
{
    return A_DOUBLE != 8 || A_INT != 4 || sizeof slot != 2 || ((unsigned long)&slot % 16) != 0 || sizeof dims != sizeof(int) * _Alignof(int);
}
#elif BUSTER_CASE == 12
#define ALIGN_PTR(T) _Generic((T *)0, char *: _Alignof(char), short *: _Alignof(short), int *: _Alignof(int), double *: _Alignof(double), default: 0)
_Static_assert(ALIGN_PTR(char) == 1 && ALIGN_PTR(short) == 2, "generic small");
_Static_assert(ALIGN_PTR(int) == 4 && ALIGN_PTR(double) == 8, "generic wide");
int main(void)
{
    return ALIGN_PTR(int) != _Alignof(int) || ALIGN_PTR(long) != 0 || _Alignof(char) != 1;
}
#elif BUSTER_CASE == 13
struct Cell { _Alignas(16) int v; char c; };
struct Grid { char tag; struct Cell cells[2]; char end; };
_Static_assert(offsetof(struct Grid, cells) == 16 && offsetof(struct Grid, end) == 48, "grid offsets");
_Static_assert(sizeof(struct Grid) == 64 && _Alignof(struct Grid) == 16, "grid layout");
int main(void)
{
    struct Grid g = { 0 };
    return _Alignof(struct Grid) != 16 || ((unsigned long)&g.cells[1] % 16) != 0 || offsetof(struct Grid, end) != 48;
}
#elif BUSTER_CASE == 14
typedef struct { char c; } Tiny;
typedef struct { double d; } Wide;
_Alignas(Wide) Tiny combo[2][3];
_Static_assert(_Alignof(Wide) == 8, "wide typedef");
int main(void)
{
    _Alignas(Wide) char local[3] = { 1, 2, 3 };
    return ((unsigned long)&combo % 8) != 0 || ((unsigned long)&local % 8) != 0 || sizeof combo != 6 || local[2] != 3 || _Alignof(Tiny) != 1;
}
#elif BUSTER_CASE == 15
struct Wide { char c; _Alignas(16) long double ld; };
_Static_assert(offsetof(struct Wide, ld) == 16 && sizeof(struct Wide) == 32, "wide layout");
int main(void)
{
    struct Wide w = { 1, 2.5L };
    return ((unsigned long)&w.ld % 16) != 0 || w.ld != 2.5L || w.c != 1 || _Alignof(struct Wide) != 16;
}
#elif BUSTER_CASE == 16
struct Exact { char a; _Alignas(1) char b; _Alignas(char) char c; };
_Static_assert(offsetof(struct Exact, a) == 0 && offsetof(struct Exact, b) == 1, "minimum offsets");
_Static_assert(offsetof(struct Exact, c) == 2 && sizeof(struct Exact) == 3 && _Alignof(struct Exact) == 1, "minimum layout");
int main(void)
{
    _Alignas(1) char one[3] = { 1, 2, 3 };
    _Alignas(char) char two = 4;
    return one[2] != 3 || two != 4 || _Alignof(char) != 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
