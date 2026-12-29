// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Positive C23 controls for u8 character literals and u8 string element type (#6769).
// Each BUSTER_CASE is an independent program: zero means every check matched.

#ifndef BUSTER_CASE
#error "define BUSTER_CASE to 1..16"
#endif
#if BUSTER_CASE < 1 || BUSTER_CASE > 16
#error "BUSTER_CASE must be 1..16"
#endif

#if BUSTER_CASE == 1
// Ordinary ASCII u8 character literals have unsigned char type and byte values.
int main(void)
{
    int r = 0;
    if (_Generic(u8'A', unsigned char: 1, default: 0) != 1 || sizeof(u8'A') != 1 ||
        u8'A' != 65 || u8'0' != 48 || u8' ' != 32 || u8'~' != 126 || u8'"' != 34)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 2
// Simple escapes in u8 character literals have unsigned char type and standard values.
int main(void)
{
    int r = 0;
    if (_Generic(u8'\n', unsigned char: 1, default: 0) != 1 ||
        u8'\a' != 7 || u8'\b' != 8 || u8'\f' != 12 || u8'\n' != 10 ||
        u8'\r' != 13 || u8'\t' != 9 || u8'\v' != 11 ||
        u8'\\' != 92 || u8'\'' != 39 || u8'\"' != 34 || u8'\?' != 63)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 3
// Octal escapes in u8 character literals fill one unsigned byte, including 0 and 255.
int main(void)
{
    int r = 0;
    if (_Generic(u8'\377', unsigned char: 1, default: 0) != 1 ||
        u8'\0' != 0 || u8'\7' != 7 || u8'\40' != 32 || u8'\101' != 65 || u8'\377' != 255)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 4
// Hexadecimal escapes in u8 character literals fill one unsigned byte, including 0 and 255.
int main(void)
{
    int r = 0;
    if (_Generic(u8'\xff', unsigned char: 1, default: 0) != 1 ||
        u8'\x0' != 0 || u8'\x7f' != 127 || u8'\x80' != 128 || u8'\xff' != 255)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 5
// Elements of u8 string literals have unsigned char type.
int main(void)
{
    int r = 0;
    if (_Generic(*u8"abc", unsigned char: 1, default: 0) != 1 ||
        _Generic(u8"abc"[1], unsigned char: 1, default: 0) != 1 ||
        sizeof(u8"abc"[0]) != 1)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 6
// u8 string literals form unsigned char arrays and decay to unsigned char pointers.
int main(void)
{
    int r = 0;
    if (_Generic(&u8"abc", unsigned char (*)[4]: 1, default: 0) != 1 ||
        _Generic(u8"abc", unsigned char *: 1, default: 0) != 1 ||
        _Generic(&u8"", unsigned char (*)[1]: 1, default: 0) != 1 ||
        _Generic(u8"", unsigned char *: 1, default: 0) != 1)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 7
// ASCII u8 strings expose their bytes and terminating NUL, including the empty string.
int main(void)
{
    int r = 0;
    if (sizeof(u8"") != 1 || u8""[0] != 0 ||
        sizeof(u8"Ab0~") != 5 || u8"Ab0~"[0] != 65 || u8"Ab0~"[1] != 98 ||
        u8"Ab0~"[2] != 48 || u8"Ab0~"[3] != 126 || u8"Ab0~"[4] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 8
// Simple escapes in u8 strings contribute their standard single-byte values.
int main(void)
{
    const unsigned char s[] = u8"\a\b\f\n\r\t\v\\\'\"\?";
    int r = 0;
    if (sizeof s != 12 || s[0] != 7 || s[1] != 8 || s[2] != 12 || s[3] != 10 ||
        s[4] != 13 || s[5] != 9 || s[6] != 11 || s[7] != 92 || s[8] != 39 ||
        s[9] != 34 || s[10] != 63 || s[11] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 9
// Octal escapes in u8 strings produce bytes, stop after three digits, and can embed NUL.
int main(void)
{
    const unsigned char s[] = u8"\0\7\40\101\377";
    const unsigned char t[] = u8"\1234";
    int r = 0;
    if (sizeof s != 6 || s[0] != 0 || s[1] != 7 || s[2] != 32 || s[3] != 65 ||
        s[4] != 255 || s[5] != 0 || sizeof t != 3 || t[0] != 83 || t[1] != 52 || t[2] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 10
// Hexadecimal escapes in u8 strings produce bytes, stop at a non-hex digit, and allow leading zeros.
int main(void)
{
    const unsigned char s[] = u8"\x0\x7f\x41G\x80\xff";
    const unsigned char t[] = u8"\x000041";
    int r = 0;
    if (sizeof s != 7 || s[0] != 0 || s[1] != 127 || s[2] != 65 || s[3] != 71 ||
        s[4] != 128 || s[5] != 255 || s[6] != 0 ||
        sizeof t != 2 || t[0] != 65 || t[1] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 11
// Two-byte universal names in u8 strings become their UTF-8 byte pairs.
int main(void)
{
    const unsigned char s[] = u8"\u00a0\u00e9\u07ff";
    int r = 0;
    if (sizeof s != 7 || s[0] != 0xc2 || s[1] != 0xa0 || s[2] != 0xc3 ||
        s[3] != 0xa9 || s[4] != 0xdf || s[5] != 0xbf || s[6] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 12
// Three-byte universal names in u8 strings become their UTF-8 byte triples.
int main(void)
{
    const unsigned char s[] = u8"\u0800\u20ac\ud7ff\ue000";
    int r = 0;
    if (sizeof s != 13 || s[0] != 0xe0 || s[1] != 0xa0 || s[2] != 0x80 ||
        s[3] != 0xe2 || s[4] != 0x82 || s[5] != 0xac ||
        s[6] != 0xed || s[7] != 0x9f || s[8] != 0xbf ||
        s[9] != 0xee || s[10] != 0x80 || s[11] != 0x80 || s[12] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 13
// Four-byte universal names in u8 strings become their UTF-8 byte quads.
int main(void)
{
    const unsigned char s[] = u8"\U00010000\U0001F600\U0010FFFF";
    int r = 0;
    if (sizeof s != 13 || s[0] != 0xf0 || s[1] != 0x90 || s[2] != 0x80 ||
        s[3] != 0x80 || s[4] != 0xf0 || s[5] != 0x9f || s[6] != 0x98 ||
        s[7] != 0x80 || s[8] != 0xf4 || s[9] != 0x8f || s[10] != 0xbf ||
        s[11] != 0xbf || s[12] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 14
// ASCII and mixed-width universal names combine in source order in u8 strings.
int main(void)
{
    const unsigned char s[] = u8"A\u00e9\u20ac\U0001F600Z";
    int r = 0;
    if (sizeof s != 12 || s[0] != 0x41 || s[1] != 0xc3 || s[2] != 0xa9 ||
        s[3] != 0xe2 || s[4] != 0x82 || s[5] != 0xac || s[6] != 0xf0 ||
        s[7] != 0x9f || s[8] != 0x98 || s[9] != 0x80 || s[10] != 0x5a || s[11] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 15
// Adjacent u8 string literals concatenate into one unsigned char array.
int main(void)
{
    const unsigned char s[] = u8"A\u00e9" u8"\u20ac\U0001F600Z";
    int r = 0;
    if (_Generic(&(u8"ab" u8"cd"), unsigned char (*)[5]: 1, default: 0) != 1 ||
        sizeof s != 12 || s[0] != 0x41 || s[1] != 0xc3 || s[2] != 0xa9 ||
        s[3] != 0xe2 || s[4] != 0x82 || s[5] != 0xac || s[6] != 0xf0 ||
        s[7] != 0x9f || s[8] != 0x98 || s[9] != 0x80 || s[10] != 0x5a || s[11] != 0)
    {
        r = 1;
    }
    return r;
}
#elif BUSTER_CASE == 16
// A u8 string literal initializes a static unsigned char array with its encoded bytes.
int main(void)
{
    static const unsigned char s[] = u8"A\u00e9\101\x42";
    int r = 0;
    if (sizeof s != 6 || s[0] != 0x41 || s[1] != 0xc3 || s[2] != 0xa9 ||
        s[3] != 0x41 || s[4] != 0x42 || s[5] != 0)
    {
        r = 1;
    }
    return r;
}
#endif
