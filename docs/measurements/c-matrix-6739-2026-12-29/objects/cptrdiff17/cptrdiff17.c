// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental <stddef.h> differential controls for #6739: select one with -DBUSTER_CASE=1..16.
#include <stddef.h>

#if BUSTER_CASE == 1
struct Inner { int i; char c; };
struct Outer { char h; struct Inner in; long t; };
int main(void)
{
    return !(offsetof(struct Outer, in.c) == offsetof(struct Outer, in) + offsetof(struct Inner, c)
             && offsetof(struct Outer, in) >= sizeof(char) && offsetof(struct Outer, t) > offsetof(struct Outer, in.c));
}
#elif BUSTER_CASE == 2
struct Leaf { int value; };
union Wrap { struct Leaf leaf; long l; };
struct Root { char tag; union Wrap wrap; };
int main(void)
{
    const size_t off = offsetof(struct Root, wrap.leaf.value);
    return !(off == offsetof(struct Root, wrap) + offsetof(union Wrap, leaf) + offsetof(struct Leaf, value)
             && offsetof(union Wrap, leaf) == 0 && off >= offsetof(struct Root, wrap)
             && offsetof(struct Root, wrap) >= sizeof(char));
}
#elif BUSTER_CASE == 3
struct Field { char c; long n; };
static const size_t field_off = offsetof(struct Field, n);
static char field_bytes[offsetof(struct Field, n) + 1];
int main(void)
{
    return !(field_off == offsetof(struct Field, n) && sizeof(field_bytes) == field_off + (size_t)1
             && field_off >= sizeof(long) && field_bytes[0] == 0);
}
#elif BUSTER_CASE == 4
_Static_assert(sizeof(size_t) == sizeof(void *), "LP64 size_t");
_Static_assert((size_t)0 - (size_t)1 > (size_t)0, "size_t unsigned");
int main(void)
{
    const size_t zero = 0;
    const size_t last = zero - (size_t)1;
    return !(last > zero && last + (size_t)1 == zero && sizeof(size_t) == (size_t)8);
}
#elif BUSTER_CASE == 5
struct Sample { char small[5]; int wide; };
int main(void)
{
    const size_t whole = sizeof(struct Sample);
    const size_t member = offsetof(struct Sample, wide);
    const int kind = _Generic(offsetof(struct Sample, wide), size_t: 1, default: 0);
    return !(whole > member && member >= (size_t)5 && member % _Alignof(int) == 0 && kind == 1
             && _Generic(sizeof(struct Sample), size_t: 1, default: 0));
}
#elif BUSTER_CASE == 6
_Static_assert(sizeof(ptrdiff_t) == sizeof(void *), "LP64 ptrdiff_t");
_Static_assert((ptrdiff_t)-1 < (ptrdiff_t)0, "ptrdiff_t signed");
int main(void)
{
    const ptrdiff_t minus = -1;
    return !(minus < 0 && (ptrdiff_t)0 - minus == (ptrdiff_t)1 && sizeof(ptrdiff_t) == (size_t)8);
}
#elif BUSTER_CASE == 7
int main(void)
{
    int values[8] = {0};
    const ptrdiff_t forward = &values[7] - &values[2];
    const ptrdiff_t backward = &values[2] - &values[7];
    return !(forward == 5 && backward == -5 && &values[0] - &values[0] == 0);
}
#elif BUSTER_CASE == 8
int main(void)
{
    char buffer[16] = {0};
    char *const start = buffer + 3;
    char *const finish = buffer + 12;
    return !(finish - start == 9 && start - buffer == 3 && finish == buffer + 12 && *start == 0);
}
#elif BUSTER_CASE == 9
static char storage[10];
static char *const middle = storage + 4;
int main(void)
{
    return !(middle == storage + 4 && middle - storage == 4 && storage[0] == 0);
}
#elif BUSTER_CASE == 10
int main(void)
{
    int *const null_object = NULL;
    void *const null_void = NULL;
    return !(null_object == NULL && null_void == NULL && null_object == 0 && !null_object);
}
#elif BUSTER_CASE == 11
static int *const static_null = NULL;
static void *const static_void_null = NULL;
int main(void)
{
    int local = 0;
    int *const chosen = 1 ? NULL : &local;
    return !(static_null == NULL && static_void_null == NULL && chosen == NULL && local == 0);
}
#elif BUSTER_CASE == 12
_Static_assert(_Alignof(max_align_t) >= _Alignof(long double), "max_align_t long double");
_Static_assert(_Alignof(max_align_t) >= _Alignof(void *), "max_align_t pointer");
int main(void)
{
    return !(_Alignof(max_align_t) >= _Alignof(long double) && _Alignof(max_align_t) >= _Alignof(void *)
             && _Alignof(max_align_t) >= _Alignof(double));
}
#elif BUSTER_CASE == 13
struct Aligned { char prefix; _Alignas(max_align_t) char member; };
_Static_assert(_Alignof(struct Aligned) >= _Alignof(max_align_t), "_Alignas raises struct alignment");
int main(void)
{
    _Alignas(max_align_t) char local = 0;
    const size_t off = offsetof(struct Aligned, member);
    return !(off >= _Alignof(max_align_t) && off % _Alignof(max_align_t) == 0 && local == 0);
}
#elif BUSTER_CASE == 14
struct Holder { char lead; max_align_t aligned; char tail; };
int main(void)
{
    const size_t a = offsetof(struct Holder, aligned);
    const size_t b = offsetof(struct Holder, tail);
    return !(a % _Alignof(max_align_t) == 0 && b >= a + sizeof(max_align_t)
             && _Alignof(struct Holder) >= _Alignof(max_align_t));
}
#elif BUSTER_CASE == 15
struct Point { int x; int y; };
int main(void)
{
    const int a = _Generic((size_t)0, size_t: 1, default: 0);
    const int b = _Generic((ptrdiff_t)0, ptrdiff_t: 1, default: 0);
    const int c = _Generic(offsetof(struct Point, y), size_t: 1, default: 0);
    const int d = _Generic(_Alignof(max_align_t), size_t: 1, default: 0);
    return !(a == 1 && b == 1 && c == 1 && d == 1);
}
#elif BUSTER_CASE == 16
_Static_assert(_Generic((size_t)0, ptrdiff_t: 1, size_t: 2, default: 0) == 2, "generic size_t");
int main(void)
{
    const int a = _Generic((const char *)0, char *: 2, const char *: 1, default: 0);
    const int b = _Generic((void *)0, const void *: 2, void *: 3, default: 0);
    const int c = _Generic((long)0, int: 4, long: 5, default: 0);
    return !(a == 1 && b == 3 && c == 5);
}
#else
#error "BUSTER_CASE must be 1 through 16"
#endif
