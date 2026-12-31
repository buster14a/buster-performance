// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C99 UCN identifier controls (#5915). Select one with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
static int caf\u00e9 = 7;
int main(void)
{
    return (caf\U000000E9 + caf\u00e9 == 14) ? 0 : 1;
}
#elif BUSTER_CASE == 2
static int \u03be\u03c8(int n)
{
    return n + 3;
}
int main(void)
{
    return \U000003BE\u03C8(4) == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 3
typedef int \u4e2d\u6587;
int main(void)
{
    \U00004E2D\u6587 value = 5;
    return value == 5 ? 0 : 1;
}
#elif BUSTER_CASE == 4
enum
{
    caf\u00e9 = 2,
    \u03be\u03c8 = 5
};
int main(void)
{
    return (caf\u00E9 == 2 && \U000003BE\u03C8 == 5) ? 0 : 1;
}
#elif BUSTER_CASE == 5
static int buster_delta(int \u00e9, int \U000000f1)
{
    return \U000000E9 - \u00F1;
}
int main(void)
{
    return buster_delta(11, 4) == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 6
struct Buster\u4e2d
{
    int caf\u00e9;
};
int main(void)
{
    struct Buster\u4E2D item = { .caf\u00E9 = 9 };
    return item.caf\U000000E9 == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 7
#define BUSTER_SUM(\u03be, \u03c8) ((\U000003BE) * 10 + (\u03C8))
int main(void)
{
    int result = BUSTER_SUM(3, 4);
    return result == 34 ? 0 : 1;
}
#elif BUSTER_CASE == 8
#define BUSTER_TWICE(x) ((x) * 2)
static int \U00004E2D\u6587 = 12;
int main(void)
{
    return BUSTER_TWICE(\u4e2d\u6587) == 24 ? 0 : 1;
}
#elif BUSTER_CASE == 9
#define BUSTER_\u03be\u03c8 (17 + 4)
int main(void)
{
    int value = BUSTER_\U000003BE\u03C8;
    return value == 21 ? 0 : 1;
}
#elif BUSTER_CASE == 10
#define BUSTER_caf\u00e9 7
#if !defined(BUSTER_caf\u00E9) || BUSTER_caf\U000000E9 != 7
#undef BUSTER_caf\u00e9
#define BUSTER_caf\u00e9 1
#endif
int main(void)
{
    return BUSTER_caf\u00e9 == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 11
#define BUSTER_ALIAS \u4e2d\u6587
static int \u4E2D\u6587 = 13;
int main(void)
{
    return (BUSTER_ALIAS == 13 && \U00004E2D\u6587 == 13) ? 0 : 1;
}
#elif BUSTER_CASE == 12
#define BUSTER_CAT(a, b) a ## b
static int caf\u00e9 = 15;
int main(void)
{
    return BUSTER_CAT(caf, \U000000E9) == 15 ? 0 : 1;
}
#elif BUSTER_CASE == 13
#define BUSTER_CAT(a, b) a ## b
static int \u4e2d\u6587 = 19;
int main(void)
{
    return BUSTER_CAT(\u4E2D, \U00006587) == 19 ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int caf\u00e9 = 23;
    int outer = caf\u00E9;
    {
        int caf\U000000E9 = 4;
        return (outer == 23 && caf\u00e9 == 4) ? 0 : 1;
    }
}
#elif BUSTER_CASE == 15
static int buster_pick(int \u4e2d\u6587);
static int buster_pick(int \U00004E2D\u6587)
{
    return \u4e2D\u6587 + 1;
}
int main(void)
{
    return buster_pick(6) == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 16
#define BUSTER_CAT(a, b) a ## b
static int \u03be\u03c8_code = 31;
int main(void)
{
    return BUSTER_CAT(\U000003BE\u03C8, _code) == 31 ? 0 : 1;
}
#else
#error "define BUSTER_CASE to 1..16"
#endif
