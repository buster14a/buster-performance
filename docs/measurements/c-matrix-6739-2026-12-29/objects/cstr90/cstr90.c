/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/*
 * C90 string-literal conformance cases. Select one with -DBUSTER_CASE=1..16.
 */
#if BUSTER_CASE == 1
int main(void)
{
    const char s[] = "ab" "cd";
    int ok = sizeof s == 5 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c'
        && s[3] == 'd' && s[4] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 2
int main(void)
{
    const char s[] = "" "a\t" /* join */
        "b\n" "";
    int ok = sizeof s == 5 && s[0] == 'a' && s[1] == '\t' && s[2] == 'b'
        && s[3] == '\n' && s[4] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 3
int main(void)
{
    const char a[] = "\12";
    const char b[] = "\1" "2";
    int ok = sizeof a == 2 && (unsigned char)a[0] == 012 && sizeof b == 3
        && (unsigned char)b[0] == 1 && b[1] == '2' && b[2] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 4
int main(void)
{
    const char a[] = "\1012";
    const char b[] = "\18";
    int ok = sizeof a == 3 && a[0] == 'A' && a[1] == '2' && a[2] == '\0'
        && sizeof b == 3 && (unsigned char)b[0] == 1 && b[1] == '8'
        && b[2] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 5
int main(void)
{
    const char a[] = "\01";
    const char b[] = "\0" "1";
    int ok = sizeof a == 2 && (unsigned char)a[0] == 1 && a[1] == '\0'
        && sizeof b == 3 && (unsigned char)b[0] == 0 && b[1] == '1'
        && b[2] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 6
int main(void)
{
    const char s[] = "\x41G\x7fZ";
    int ok = sizeof s == 5 && s[0] == 'A' && s[1] == 'G'
        && (unsigned char)s[2] == 0x7f && s[3] == 'Z' && s[4] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 7
int main(void)
{
    const char a[] = "\x4" "1";
    const char b[] = "\x41" "42";
    int ok = sizeof a == 3 && (unsigned char)a[0] == 0x04 && a[1] == '1'
        && a[2] == '\0' && sizeof b == 4 && b[0] == 'A' && b[1] == '4'
        && b[2] == '2' && b[3] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 8
int main(void)
{
    const char s[] = "a\0b";
    int ok = sizeof s == 4 && s[0] == 'a' && (unsigned char)s[1] == 0
        && s[2] == 'b' && (unsigned char)s[3] == 0;
    return !ok;
}
#elif BUSTER_CASE == 9
int main(void)
{
    const char s[] = "\000x" "y";
    int ok = sizeof s == 4 && (unsigned char)s[0] == 0 && s[1] == 'x'
        && s[2] == 'y' && (unsigned char)s[3] == 0;
    return !ok;
}
#elif BUSTER_CASE == 10
int main(void)
{
    char s[] = "abc";
    int ok = sizeof s == 4 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c'
        && s[3] == '\0';
    return !ok;
}
#elif BUSTER_CASE == 11
int main(void)
{
    char s[3] = "abc";
    int ok = sizeof s == 3 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c';
    return !ok;
}
#elif BUSTER_CASE == 12
int main(void)
{
    char a[4] = "abc";
    char b[6] = "ab";
    int ok = sizeof a == 4 && a[0] == 'a' && a[1] == 'b' && a[2] == 'c'
        && (unsigned char)a[3] == 0 && sizeof b == 6 && b[0] == 'a'
        && b[1] == 'b' && (unsigned char)b[2] == 0 && (unsigned char)b[5] == 0;
    return !ok;
}
#elif BUSTER_CASE == 13
int main(void)
{
    char s[] = { "ab" "cd" };
    char e[] = "";
    int ok = sizeof s == 5 && s[0] == 'a' && s[1] == 'b' && s[2] == 'c'
        && s[3] == 'd' && (unsigned char)s[4] == 0 && sizeof e == 1
        && (unsigned char)e[0] == 0;
    return !ok;
}
#elif BUSTER_CASE == 14
int main(void)
{
    const char *base = "abc";
    const char *term = base + 3;
    const char *past = base + 4;
    int ok = *(base + 1) == 'b' && term[0] == '\0'
        && past - base == 4 && past > term;
    return !ok;
}
#elif BUSTER_CASE == 15
int main(void)
{
    const char *base = "wxyz";
    const char *tail = base + 3;
    const char *p = tail - 2;
    int ok = p[-1] == 'w' && p[0] == 'x' && p[1] == 'y'
        && p[2] == 'z' && p[3] == '\0' && tail - p == 2;
    return !ok;
}
#elif BUSTER_CASE == 16
#include <stddef.h>
#include <stdlib.h>
int main(void)
{
    wchar_t w = (wchar_t)0;
    char b[2] = { 0, 0 };
    int n = mbtowc(&w, "A", 1);
    int m = wctomb(b, w);
    return !(n == 1 && m == 1 && b[0] == 'A' && b[1] == '\0');
}
#else
#error "BUSTER_CASE must be 1 through 16"
#endif
