// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C17 preprocessor controls for #6739: build one case with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
_Static_assert(__STDC__ == 1, "__STDC__ is 1");
int main(void)
{
    return __STDC__ != 1;
}
#elif BUSTER_CASE == 2
_Static_assert(__STDC_VERSION__ == 201710L, "C17 version");
int main(void)
{
    return _Generic(__STDC_VERSION__, long: 0, default: 1);
}
#elif BUSTER_CASE == 3
_Static_assert(__STDC_HOSTED__ == 1, "hosted implementation");
int main(void)
{
    return __STDC_HOSTED__ != 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int first = __LINE__;
    int second = __LINE__;
    const char file[] = __FILE__;
    return !(second == first + 1 && sizeof file == sizeof(__FILE__) && sizeof file > 1 && file[0] != '\0');
}
#elif BUSTER_CASE == 5
_Static_assert(sizeof(__DATE__) == 12 && sizeof(__TIME__) == 9, "date/time shapes");
int main(void)
{
    const char *d = __DATE__, *t = __TIME__;
    int ok = d[3] == ' ' && d[6] == ' ' && t[2] == ':' && t[5] == ':';
    for (int i = 0; i < 8; i += 1) ok = ok && (t[i] == ':' || (t[i] >= '0' && t[i] <= '9'));
    for (int i = 7; i < 11; i += 1) ok = ok && d[i] >= '0' && d[i] <= '9';
    return !(ok && d[0] >= 'A' && d[0] <= 'Z' && d[1] >= 'a' && d[1] <= 'z' && d[2] >= 'a' && d[2] <= 'z' && (d[4] == ' ' || (d[4] >= '0' && d[4] <= '9')) && d[5] >= '0' && d[5] <= '9');
}
#elif BUSTER_CASE == 6
#if 0
#error "dead nested branch"
#elif defined(BUSTER_CASE) && BUSTER_CASE == 6
#define PICK 0
#else
#define PICK 1
#endif
int main(void) { return PICK; }
#elif BUSTER_CASE == 7
#define FIRST(a, b) a
#define SECOND(a, b) b
_Static_assert(FIRST(7, ) == 7 && SECOND(, 8) == 8, "empty macro arguments");
int main(void)
{
    int a = FIRST(7, );
    int b = SECOND(, 8);
    return !(a == 7 && b == 8);
}
#elif BUSTER_CASE == 8
#define ID(x) x
#define PASS(x) ID(x)
int main(void)
{
    int PASS() value = 9;
    return ID() value != 9;
}
#elif BUSTER_CASE == 9
#define JOIN3(a, b, c) ((a) * 100 + (b) * 10 + (c))
#define CALL(f, ...) f(__VA_ARGS__)
_Static_assert(CALL(JOIN3, 1, 2, 3) == 123, "variadic substitution");
int main(void)
{
    int v = CALL(JOIN3, 4, 5, 6);
    return v != 456;
}
#elif BUSTER_CASE == 10
#define ADD0(a, ...) ((a) + 0 __VA_ARGS__)
_Static_assert(ADD0(4, + 5) == 9, "variadic tokens");
_Static_assert(ADD0(4, ) == 4, "empty variadic argument");
int main(void)
{
    return ADD0(10, - 3) != 7 || ADD0(10, ) != 10;
}
#elif BUSTER_CASE == 11
#define CAT(a, b) a ## b
_Static_assert(CAT(1, ) == 1 && CAT(, 2) == 2 && CAT(3, 4) == 34, "token pasting");
int main(void)
{
    int CAT(left, ) = CAT(3, 4);
    int right CAT(, ) = CAT(, 5);
    return !(left == 34 && right == 5);
}
#elif BUSTER_CASE == 12
#define STR(x) #x
_Static_assert(sizeof(STR()) == 1 && sizeof(STR( )) == 1 && sizeof(STR(abc)) == 4, "stringization");
int main(void)
{
    const char *empty = STR();
    const char *word = STR(abc);
    return !(empty[0] == '\0' && word[0] == 'a' && word[1] == 'b' && word[2] == 'c' && word[3] == '\0');
}
#elif BUSTER_CASE == 13
#define VALUE 42
#define STR(x) #x
#define XSTR(x) STR(x)
_Static_assert(sizeof(STR(VALUE)) == 6 && sizeof(XSTR(VALUE)) == 3, "stringize prescan");
int main(void)
{
    return !(STR(VALUE)[0] == 'V' && STR(VALUE)[5] == '\0' && XSTR(VALUE)[0] == '4' && XSTR(VALUE)[1] == '2' && XSTR(VALUE)[2] == '\0');
}
#elif BUSTER_CASE == 14
#define N 7
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
int main(void)
{
    int CAT(v, N) = XCAT(1, N);
    return !(vN == 17 && CAT(v, N) == vN);
}
#elif BUSTER_CASE == 15
#define TWO 2
#define ALIAS TWO
#define INC(x) ((x) + ALIAS)
#define INVOKE INC
int main(void)
{
    return !(INVOKE(40) == 42 && ALIAS == 2 && INC(1) == 3);
}
#elif BUSTER_CASE == 16
#line 700 "ccontrol17-line.c"
_Static_assert(__LINE__ == 700, "line directive");
static const char file[] = __FILE__;
int main(void)
{
    int line = __LINE__;
    return !(line == 704 && sizeof file == 18 && file[10] == '-' && file[16] == 'c' && file[17] == '\0');
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
