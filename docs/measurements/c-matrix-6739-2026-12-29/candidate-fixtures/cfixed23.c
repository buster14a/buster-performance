// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C23 fixed underlying type enum controls; compile one with -DBUSTER_CASE=1..16. */
#if BUSTER_CASE == 1
enum E : unsigned short { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short) && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 2
enum E : char { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(char) && _Alignof(enum E) == _Alignof(char) && _Generic(e, char: 1, default: 0) == 1 && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 3
enum E : signed char { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(signed char) && _Alignof(enum E) == _Alignof(signed char) && _Generic(e, signed char: 1, default: 0) == 1 && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 4
enum E : unsigned char { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(unsigned char) && _Alignof(enum E) == _Alignof(unsigned char) && _Generic(e, unsigned char: 1, default: 0) == 1 && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 5
enum E : unsigned short;
enum E : unsigned short { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short) && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 6
enum E : char;
enum E : char { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(char) && _Alignof(enum E) == _Alignof(char) && _Generic(e, char: 1, default: 0) == 1 && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 7
enum E : signed char;
enum E : signed char { A = 1 };
int main(void)
{
    enum E e = A;
    return sizeof(enum E) == sizeof(signed char) && _Alignof(enum E) == _Alignof(signed char) && _Generic(e, signed char: 1, default: 0) == 1 && e == A ? 0 : 1;
}
#elif BUSTER_CASE == 8
enum E : unsigned short;
_Static_assert(sizeof(enum E) == sizeof(unsigned short), "size before definition");
_Static_assert(_Alignof(enum E) == _Alignof(unsigned short), "align before definition");
enum E : unsigned short { A = 1 };
int main(void)
{
    enum E e = A;
    return e == A && A == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 9
enum A : char;
enum B : signed char;
_Static_assert(sizeof(enum A) == sizeof(char) && _Alignof(enum A) == _Alignof(char), "plain char before definition");
_Static_assert(sizeof(enum B) == sizeof(signed char) && _Alignof(enum B) == _Alignof(signed char), "signed char before definition");
enum A : char { X = 1 };
enum B : signed char { Y = 2 };
int main(void)
{
    return sizeof(enum A) == sizeof(char) && sizeof(enum B) == sizeof(signed char) && X == 1 && Y == 2 ? 0 : 1;
}
#elif BUSTER_CASE == 10
enum E : unsigned short;
enum E : unsigned short { A = 1 };
enum E : unsigned short;
enum E : unsigned short;
static enum E after = A;
int main(void)
{
    enum E e = after;
    return sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short) && e == A && after == A ? 0 : 1;
}
#elif BUSTER_CASE == 11
enum E : unsigned short;
static enum E first;
static enum E second;
enum E : unsigned short { A = 1, B = 2 };
int main(void)
{
    first = A;
    second = B;
    return first == A && second == B && sizeof(first) == sizeof(unsigned short) && sizeof(second) == sizeof(unsigned short) ? 0 : 1;
}
#elif BUSTER_CASE == 12
struct S { int x; };
int main(void)
{
    {
        enum S : unsigned char { V = 5 };
        _Static_assert(sizeof(enum S) == sizeof(unsigned char) && _Alignof(enum S) == _Alignof(unsigned char) && V == 5, "inner fixed enum shadows struct");
    }
    return sizeof(struct S) == sizeof(int) ? 0 : 1;
}
#elif BUSTER_CASE == 13
enum S : unsigned short { O = 7 };
int main(void)
{
    {
        enum S : unsigned char { I = 5 };
        _Static_assert(sizeof(enum S) == sizeof(unsigned char) && _Alignof(enum S) == _Alignof(unsigned char) && I == 5, "inner fixed enum shadows enum");
    }
    enum S w = O;
    return sizeof(enum S) == sizeof(unsigned short) && _Alignof(enum S) == _Alignof(unsigned short) && w == O && O == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 14
enum E : unsigned short { A = 1 };
int main(void)
{
    {
        enum E { A = 5 };
        _Static_assert(sizeof(enum E) == sizeof(int) && A == 5, "inner ordinary enum shadows fixed enum");
    }
    enum E w = A;
    return sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short) && w == A && A == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 15
enum E : unsigned short { A = 1 };
int main(void)
{
    enum E outer = A;
    {
        enum E : unsigned char { A = 2 };
        _Static_assert(sizeof(enum E) == sizeof(unsigned char) && A == 2, "inner fixed enum shadows file scope");
    }
    return sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short) && outer == A && A == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    enum E : unsigned short;
    _Static_assert(sizeof(enum E) == sizeof(unsigned short) && _Alignof(enum E) == _Alignof(unsigned short), "block scope forward");
    enum E obj;
    enum E : unsigned short { A = 3 };
    obj = A;
    return sizeof(obj) == sizeof(unsigned short) && obj == A && A == 3 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
