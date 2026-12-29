// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C99 universal character names and escapes; compile with -DBUSTER_CASE=1..16. */

#if BUSTER_CASE == 1
int caf\u00E9 = 40;
int caf\u00C9 = 2;
int main(void)
{
    return caf\u00E9 + caf\u00C9 == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 2
int \U000003B1lpha = 40;
int main(void)
{
    \U000003B1lpha += 2;
    return \U000003B1lpha == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 3
struct S { int \u03B1; };
int f\u00E9(void)
{
    struct S s = { 42 };
    return s.\u03B1;
}
int main(void)
{
    return f\u00E9() == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 4
#define \u03B1 19
#define \u03B2 23
int main(void)
{
    int sum = \u03B1 + \u03B2;
    return sum == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 5
#define ADD\u00C9(\u03B1, \u03B2) ((\u03B1) * 10 + (\u03B2))
int main(void)
{
    int value = ADD\u00C9(4, 2);
    return value == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 6
#define \u00E9FLAG 42
#if defined(\u00E9FLAG) && \u00E9FLAG == 42
#define \u00E9OK 0
#else
#define \u00E9OK 1
#endif
int main(void)
{
    return \u00E9OK;
}
#elif BUSTER_CASE == 7
#define CAT_(a, b) a##b
#define CAT(a, b) CAT_(a, b)
#define PART \u00E9
int caf\u00E9 = 42;
int main(void)
{
    return CAT(caf, PART) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 8
#define JOIN(a, b) a##b
int caf\u00E9 = 42;
int main(void)
{
    return JOIN(caf, \u00E9) == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    const unsigned char *s = (const unsigned char *)"caf\u00E9";
    return sizeof("caf\u00E9") == 6 && s[0] == 'c' && s[1] == 'a' && s[2] == 'f'
        && s[3] == 0xC3 && s[4] == 0xA9 && s[5] == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    const unsigned char *s = (const unsigned char *)"x\u03B1y";
    return sizeof("x\u03B1y") == 5 && s[0] == 'x' && s[1] == 0xCE
        && s[2] == 0xB1 && s[3] == 'y' && s[4] == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    const unsigned char *s = (const unsigned char *)"\U0001F600";
    return sizeof("\U0001F600") == 5 && s[0] == 0xF0 && s[1] == 0x9F
        && s[2] == 0x98 && s[3] == 0x80 && s[4] == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    const char *s = "\u0024\u0040\u0060";
    return '\u0024' == '$' && '\u0040' == '@' && '\u0060' == '`'
        && s[0] == '$' && s[1] == '@' && s[2] == '`' && s[3] == '\0' ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    return sizeof(L'\0') == 4
        && L'\u00E9' == 0xE9 && L'\u03B1' == 0x3B1 && L'\U0001F600' == 0x1F600
        && L'\u0024' == 0x24 ? 0 : 1;
}
#elif BUSTER_CASE == 14
#include <stddef.h>
int main(void)
{
    const wchar_t w[] = L"caf\u00E9\U0001F600";
    return sizeof w == 6 * sizeof(wchar_t)
        && w[0] == 'c' && w[1] == 'a' && w[2] == 'f'
        && w[3] == 0xE9 && w[4] == 0x1F600 && w[5] == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 15
#include <stddef.h>
int main(void)
{
    const wchar_t w[] = L"\t\x62\143\u00E9\U0001F600";
    return sizeof w == 6 * sizeof(wchar_t)
        && w[0] == 9 && w[1] == 0x62 && w[2] == 0143
        && w[3] == 0xE9 && w[4] == 0x1F600 && w[5] == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    return L'\U000000E9' == 0xE9 && L'\x1F600' == 0x1F600
        && L'\777' == 0777 && L'\U00000024' == 0x24
        && L'\U00000040' == 0x40 && L'\U00000060' == 0x60 ? 0 : 1;
}
#else
#error BUSTER_CASE must be 1..16
#endif
