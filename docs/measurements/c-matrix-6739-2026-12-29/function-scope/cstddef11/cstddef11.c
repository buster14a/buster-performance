// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C11 <stddef.h> conformance cases: compile one with -DBUSTER_CASE=1..16.
#include <stddef.h>

#if BUSTER_CASE == 1
int main(void)
{
    const int type_ok = _Generic((size_t)0, unsigned long: 1, default: 0);
    const int sizeof_ok = _Generic(sizeof(int), size_t: 1, default: 0);
    return !(type_ok && sizeof_ok && (size_t)-1 > (size_t)0);
}
#elif BUSTER_CASE == 2
int main(void)
{
    int values[3];
    const ptrdiff_t diff = &values[2] - &values[0];
    const int type_ok = _Generic((ptrdiff_t)0, long: 1, default: 0);
    const int diff_ok = _Generic(&values[2] - &values[0], ptrdiff_t: 1, default: 0);
    return !(type_ok && diff_ok && diff == 2 && &values[0] - &values[2] == -2);
}
#elif BUSTER_CASE == 3
int main(void)
{
    const wchar_t value = L'\0';
    const int type_ok = _Generic((wchar_t)0, int: 1, default: 0);
    const int literal_ok = _Generic(L'A', wchar_t: 1, default: 0);
    return !(type_ok && literal_ok && value == (wchar_t)0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    int *ip = NULL;
    void *vp = NULL;
    void *zp = (void *)0;
    const int ok = (ip == NULL) && (ip == 0) && (vp == zp) && (vp == (void *)0);
    return !ok;
}
#elif BUSTER_CASE == 5
struct First { int value; long other; };
int main(void)
{
    struct First object;
    const size_t off = (size_t)((char *)&object.value - (char *)&object);
    const int type_ok = _Generic(offsetof(struct First, value), size_t: 1, default: 0);
    return !(type_ok && offsetof(struct First, value) == (size_t)0 && offsetof(struct First, value) == off);
}
#elif BUSTER_CASE == 6
struct Triple { char tag; int value; long tail; };
int main(void)
{
    struct Triple object;
    const size_t off_value = (size_t)((char *)&object.value - (char *)&object);
    const size_t off_tail = (size_t)((char *)&object.tail - (char *)&object);
    const int same = offsetof(struct Triple, value) == off_value && offsetof(struct Triple, tail) == off_tail;
    return !(same && offsetof(struct Triple, tag) == (size_t)0 && off_value < off_tail);
}
#elif BUSTER_CASE == 7
struct Constant { char tag; long value; };
_Static_assert(offsetof(struct Constant, value) < sizeof(struct Constant), "offsetof must be a constant inside its object");
int main(void)
{
    struct Constant object;
    const size_t off = (size_t)((char *)&object.value - (char *)&object);
    return !(offsetof(struct Constant, value) == off);
}
#elif BUSTER_CASE == 8
struct Inner { char flag; int value; };
struct Outer { char tag; struct Inner inner; };
int main(void)
{
    struct Outer object;
    const size_t actual = (size_t)((char *)&object.inner.value - (char *)&object);
    const size_t nested = offsetof(struct Outer, inner) + offsetof(struct Inner, value);
    return !(nested == actual && offsetof(struct Outer, inner) < nested);
}
#elif BUSTER_CASE == 9
union Value { int small; long large; };
struct Payload { char kind; union Value value; };
int main(void)
{
    struct Payload object;
    const size_t off = (size_t)((char *)&object.value - (char *)&object);
    return !(offsetof(struct Payload, value) == off && off > (size_t)0);
}
#elif BUSTER_CASE == 10
struct Buffer { char tag; int items[4]; };
int main(void)
{
    struct Buffer object;
    const size_t off = (size_t)((char *)&object.items - (char *)&object);
    const int type_ok = _Generic(offsetof(struct Buffer, items), size_t: 1, default: 0);
    return !(type_ok && offsetof(struct Buffer, items) == off && off > (size_t)0);
}
#elif BUSTER_CASE == 11
struct Layout { char tag; short data[3]; long tail; };
int main(void)
{
    struct Layout object;
    const size_t data_off = (size_t)((char *)&object.data - (char *)&object);
    const size_t tail_off = (size_t)((char *)&object.tail - (char *)&object);
    const int ok = offsetof(struct Layout, data) == data_off && offsetof(struct Layout, tail) == tail_off;
    return !(ok && data_off < tail_off && tail_off >= data_off + sizeof(object.data));
}
#elif BUSTER_CASE == 12
struct Cell { char flag; long value; };
struct Grid { char tag; struct Cell cells[2]; };
int main(void)
{
    struct Grid object;
    const size_t actual = (size_t)((char *)&object.cells[0].value - (char *)&object);
    const size_t nested = offsetof(struct Grid, cells) + offsetof(struct Cell, value);
    return !(nested == actual && nested > offsetof(struct Grid, cells));
}
#elif BUSTER_CASE == 13
int main(void)
{
    const size_t max_align = _Alignof(max_align_t);
    const size_t long_double_align = _Alignof(long double);
    const int type_ok = _Generic(_Alignof(max_align_t), size_t: 1, default: 0);
    return !(type_ok && max_align >= long_double_align && long_double_align > (size_t)0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    const size_t max_align = _Alignof(max_align_t);
    const size_t void_align = _Alignof(void *);
    const size_t int_align = _Alignof(int *);
    return !(max_align >= void_align && max_align >= int_align && void_align > (size_t)0 && int_align > (size_t)0);
}
#elif BUSTER_CASE == 15
int main(void)
{
    _Alignas(max_align_t) unsigned char storage[sizeof(max_align_t)];
    storage[0] = 42;
    const int ok = storage[0] == 42;
    return !ok;
}
#elif BUSTER_CASE == 16
int main(void)
{
    const size_t align = _Alignof(max_align_t);
    const int type_ok = _Generic(_Alignof(max_align_t), size_t: 1, default: 0);
    return !(type_ok && align > (size_t)0 && (align & (align - 1)) == (size_t)0);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
