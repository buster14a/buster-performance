/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 preprocessing controls; build one case with -DBUSTER_CASE=1..16. */

#if !defined(BUSTER_CASE)
#error BUSTER_CASE must be defined
#elif BUSTER_CASE == 1
#define ALIAS VALUE
#define VALUE 41
#define SUM (ALIAS + 1)
int main(void)
{
    return SUM != 42;
}
#elif BUSTER_CASE == 2
#define ADD(a, b) ((a) + (b))
#define TWICE(x) ADD(x, x)
#define N 3
int main(void)
{
    int value = TWICE(ADD(N, 1));
    return value != 8;
}
#elif BUSTER_CASE == 3
??=define TRI 5
int main(void)
??<
    int a??(1??) = ??< TRI ??>;
    return a??(0??) != 5;
??>
#elif BUSTER_CASE == 4
#define TWICE(x) ((x) + (x))
int main(void)
{
    int value = TWICE(4??/
);
    return value != 8;
}
#elif BUSTER_CASE == 5
int main(void)
{
    const char *text = "?\
?=";
    return !(text[0] == '?' && text[1] == '?' && text[2] == '=' &&
        text[3] == '\0');
}
#elif BUSTER_CASE == 6
int main(void)
{
    int/**/value = 1;
    value = +/**/+value;
    return value != 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int val\
ue = 1\
2;
    return val\
ue != 12;
}
#elif BUSTER_CASE == 8
int main(void)
{
    const char *text = "ab\
cd";
    return !(text[0] == 'a' && text[1] == 'b' && text[2] == 'c' &&
        text[3] == 'd' && text[4] == '\0');
}
#elif BUSTER_CASE == 9
#define BUSTER_STR(x) #x
int main(void)
{
    const char *text = BUSTER_STR("a\\b" '\\');
    return !(text[0] == '"' && text[1] == 'a' && text[2] == '\\' &&
        text[3] == '\\' && text[4] == 'b' && text[5] == '"' &&
        text[6] == ' ' && text[7] == '\'' && text[8] == '\\' &&
        text[9] == '\\' && text[10] == '\'' && text[11] == '\0');
}
#elif BUSTER_CASE == 10
#define V 9
#define BUSTER_STR(x) #x
int main(void)
{
    const char *text = BUSTER_STR(  V   +   V  );
    return !(text[0] == 'V' && text[1] == ' ' && text[2] == '+' &&
        text[3] == ' ' && text[4] == 'V' && text[5] == '\0');
}
#elif BUSTER_CASE == 11
#define A 1
#define A1 17
#define CAT(x, y) x ## y
int main(void)
{
    int value = CAT(A, 1);
    return value != 17;
}
#elif BUSTER_CASE == 12
#define BUSTER_CALL(f, x) f ## _IMPL(x)
#define BUSTER_IMPL(v) ((v) + 1)
int main(void)
{
    int value = BUSTER_CALL(BUSTER, 4);
    return value != 5;
}
#elif BUSTER_CASE == 13
#define PICK 2
#if PICK == 1
#error wrong conditional branch
#elif PICK == 2
int main(void)
{
    return 0;
}
#endif
#elif BUSTER_CASE == 14
#define FLAG 0
int main(void)
{
#if defined(FLAG) && !defined MISSING
    return 0;
#else
    return 1;
#endif
}
#elif BUSTER_CASE == 15
#if 0
#error inactive branch must be skipped
int broken = ;
#else
int main(void)
{
    return 0;
}
#endif
#elif BUSTER_CASE == 16
#define item item
int main(void)
{
    int item = 7;
    return item != 7;
}
#else
#error BUSTER_CASE must be 1 through 16
#endif
