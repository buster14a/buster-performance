// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
#if !defined(BUSTER_CASE)
#error "Define BUSTER_CASE to an integer from 1 to 16"
#elif BUSTER_CASE == 1
#define CALL3(...) add3(__VA_ARGS__)
static int add3(int a, int b, int c)
{
    return a + b + c;
}
int main(void)
{
    return CALL3(10, 20, 30) != 60;
}
#elif BUSTER_CASE == 2
#define TWICE(a, ...) (pair(a, __VA_ARGS__) + pair(a, __VA_ARGS__))
static int pair(int a, int b)
{
    return a * 10 + b;
}
int main(void)
{
    return TWICE(4, 6) != 92;
}
#elif BUSTER_CASE == 3
#define PICK(a, ...) (a)
int main(void)
{
    return PICK(17,) != 17 || PICK(-4,) != -4;
}
#elif BUSTER_CASE == 4
#define INNER(a, ...) (a)
#define MIDDLE(a, ...) INNER(a, __VA_ARGS__)
#define OUTER(a, ...) MIDDLE(a, __VA_ARGS__)
int main(void)
{
    return OUTER(29,) != 29;
}
#elif BUSTER_CASE == 5
#define PICK3(a, b, c) ((a) * 100 + (b) * 10 + (c))
#define B(...) PICK3(__VA_ARGS__)
#define A(...) B(__VA_ARGS__)
int main(void)
{
    return A(1, 2, 3) != 123;
}
#elif BUSTER_CASE == 6
#define PAIR(a, b) ((a) * 10 + (b))
#define STEP(x, ...) PAIR(x, __VA_ARGS__)
#define WRAP(x, ...) STEP(x, __VA_ARGS__)
int main(void)
{
    return WRAP(4, 7) != 47;
}
#elif BUSTER_CASE == 7
#define STR(...) #__VA_ARGS__
int main(void)
{
    static const char text[] = STR(one, two);
    return sizeof text != 9 || text[0] != 'o' || text[1] != 'n' || text[2] != 'e'
        || text[3] != ',' || text[4] != ' ' || text[5] != 't'
        || text[6] != 'w' || text[7] != 'o' || text[8] != '\0';
}
#elif BUSTER_CASE == 8
#define S(x, ...) #__VA_ARGS__
int main(void)
{
    static const char empty[] = S(tag,);
    return sizeof empty != 1 || empty[0] != '\0';
}
#elif BUSTER_CASE == 9
#define STR(...) #__VA_ARGS__
#define XSTR(...) STR(__VA_ARGS__)
#define T 7
int main(void)
{
    static const char direct[] = STR(T,T);
    static const char expanded[] = XSTR(T,T);
    return sizeof direct != 4 || direct[0] != 'T' || direct[1] != ',' || direct[2] != 'T'
        || sizeof expanded != 4 || expanded[0] != '7' || expanded[1] != ',' || expanded[2] != '7';
}
#elif BUSTER_CASE == 10
#define SPLI\
CED(a, ...) ((a) + (__VA_\
ARGS__))
int main(void)
{
    return SPLI\
CED(8, \
         9) != 17;
}
#elif BUSTER_CASE == 11
#define GLUE(a, ...) a ## __VA_ARGS__
int glued = 13;
int main(void)
{
    return GLUE(glu, ed) != 13;
}
#elif BUSTER_CASE == 12
#define GLUE(a, ...) a ## __VA_ARGS__
int kept = 19;
int main(void)
{
    return GLUE(kept,) != 19;
}
#elif BUSTER_CASE == 13
#define PASTE(a, ...) a ## __VA_ARGS__
#define FORWARD(a, ...) PASTE(a, __VA_ARGS__)
#define PRE tok
#define SUF en
int token = 23;
int main(void)
{
    return FORWARD(PRE, SUF) != 23;
}
#elif BUSTER_CASE == 14
#define CALL(f, ...) f(__VA_ARGS__)
static int plus(int a, int b)
{
    return a + b;
}
int main(void)
{
    return CALL(plus, (1, 5), (2, 6)) != 11;
}
#elif BUSTER_CASE == 15
#define COUNT(...) COUNT_I(__VA_ARGS__, 6, 5, 4, 3, 2, 1, 0)
#define COUNT_I(a, b, c, d, e, f, n, ...) n
int main(void)
{
    return COUNT(x) != 1 || COUNT(x, y) != 2 || COUNT(x, y, z) != 3
        || COUNT(a, b, c, d) != 4 || COUNT(a, b, c, d, e) != 5
        || COUNT(a, b, c, d, e, f) != 6;
}
#elif BUSTER_CASE == 16
#define COUNT_HEAD(head, ...) COUNT_I(head, __VA_ARGS__, 6, 5, 4, 3, 2, 1, 0)
#define COUNT_I(a, b, c, d, e, f, n, ...) n
int main(void)
{
    return COUNT_HEAD(tag,) != 2 || COUNT_HEAD((x, y), z) != 2
        || COUNT_HEAD((u, v), w, q) != 3;
}
#else
#error "BUSTER_CASE must be an integer from 1 to 16"
#endif
