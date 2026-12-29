// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* Independent C11 char16_t/char32_t literal controls: -DBUSTER_CASE=1..16. */
#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to 1..16"
#elif BUSTER_CASE == 1
_Static_assert(_Generic(u'A', unsigned short: 1, default: 0), "u character type");
int main(void)
{
    return (u'A' == 0x41 && u'\u00E9' == 0xE9 && u'\u20AC' == 0x20AC && u'\uFFFD' == 0xFFFD) ? 0 : 1;
}
#elif BUSTER_CASE == 2
_Static_assert(_Generic(U'A', unsigned int: 1, default: 0), "U character type");
int main(void)
{
    return (U'A' == 0x41u && U'\u00E9' == 0xE9u && U'\u20AC' == 0x20ACu && U'\uFFFD' == 0xFFFDu) ? 0 : 1;
}
#elif BUSTER_CASE == 3
_Static_assert(_Generic(u"x", unsigned short *: 1, default: 0), "u string type");
_Static_assert(sizeof(u"A\u00E9\u20AC") == 8, "u string array size");
int main(void)
{
    static const unsigned short s[] = u"A\u00E9\u20AC";
    return (sizeof(s) == 8 && s[0] == 0x41 && s[1] == 0xE9 && s[2] == 0x20AC && s[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 4
_Static_assert(_Generic(U"x", unsigned int *: 1, default: 0), "U string type");
_Static_assert(sizeof(U"A\u00E9\u20AC") == 16, "U string array size");
int main(void)
{
    static const unsigned int s[] = U"A\u00E9\u20AC";
    return (sizeof(s) == 16 && s[0] == 0x41u && s[1] == 0xE9u && s[2] == 0x20ACu && s[3] == 0u) ? 0 : 1;
}
#elif BUSTER_CASE == 5
_Static_assert(sizeof(u"\U0001F600") == 6, "u supplementary array size");
int main(void)
{
    static const unsigned short s[] = u"\U0001F600";
    return (s[0] == 0xD83D && s[1] == 0xDE00 && s[2] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 6
_Static_assert(sizeof(u"\U00010000\U0001F600") == 10, "u supplementary pair sizes");
int main(void)
{
    static const unsigned short s[] = u"\U00010000\U0001F600";
    return (s[0] == 0xD800 && s[1] == 0xDC00 && s[2] == 0xD83D && s[3] == 0xDE00 && s[4] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 7
_Static_assert(sizeof(U"\U00010000\U0001F600") == 12, "U supplementary array size");
int main(void)
{
    static const unsigned int s[] = U"\U00010000\U0001F600";
    return (s[0] == 0x10000u && s[1] == 0x1F600u && s[2] == 0u) ? 0 : 1;
}
#elif BUSTER_CASE == 8
_Static_assert(sizeof(u"A\0B") == 8, "u embedded null size");
int main(void)
{
    static const unsigned short s[] = u"A\0B";
    return (sizeof(s) == 8 && s[0] == 0x41 && s[1] == 0 && s[2] == 0x42 && s[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 9
_Static_assert(sizeof(U"A\0B") == 16, "U embedded null size");
int main(void)
{
    static const unsigned int s[] = U"A\0B";
    return (sizeof(s) == 16 && s[0] == 0x41u && s[1] == 0u && s[2] == 0x42u && s[3] == 0u) ? 0 : 1;
}
#elif BUSTER_CASE == 10
_Static_assert(sizeof(u"AB") == 6, "u literal including terminator");
int main(void)
{
    static const unsigned short a[2] = u"AB";
    static const unsigned short b[4] = u"A";
    return (sizeof(a) == 4 && sizeof(b) == 8 && a[0] == 0x41 && a[1] == 0x42 && b[0] == 0x41 && b[1] == 0 && b[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 11
_Static_assert(sizeof(U"A") == 8, "U literal including terminator");
int main(void)
{
    static const unsigned int a[2] = U"AB";
    static const unsigned int b[4] = U"\u20AC";
    return (sizeof(a) == 8 && sizeof(b) == 16 && a[0] == 0x41u && a[1] == 0x42u && b[0] == 0x20ACu && b[1] == 0u && b[3] == 0u) ? 0 : 1;
}
#elif BUSTER_CASE == 12
_Static_assert(_Generic("A" u"\u00E9" "B", unsigned short *: 1, default: 0), "mixed u string type");
_Static_assert(sizeof("A" u"\u00E9" "B") == 8, "mixed u string size");
int main(void)
{
    static const unsigned short s[] = "A" u"\u00E9" "B";
    return (sizeof(s) == 8 && s[0] == 0x41 && s[1] == 0xE9 && s[2] == 0x42 && s[3] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 13
_Static_assert(_Generic("A" U"\u20AC" "B", unsigned int *: 1, default: 0), "mixed U string type");
_Static_assert(sizeof("A" U"\u20AC" "B") == 16, "mixed U string size");
int main(void)
{
    static const unsigned int s[] = "A" U"\u20AC" "B";
    return (sizeof(s) == 16 && s[0] == 0x41u && s[1] == 0x20ACu && s[2] == 0x42u && s[3] == 0u) ? 0 : 1;
}
#elif BUSTER_CASE == 14
_Static_assert(_Generic(U'\U0001F600', unsigned int: 1, default: 0), "U supplementary character type");
int main(void)
{
    return (U'\U00010000' == 0x10000u && U'\U0001F600' == 0x1F600u && U'\u20AC' == 0x20ACu) ? 0 : 1;
}
#elif BUSTER_CASE == 15
_Static_assert(sizeof(u"A\0\U0001F600\u20AC") == 12, "u mixed array size");
int main(void)
{
    static const unsigned short s[] = u"A\0\U0001F600\u20AC";
    return (sizeof(s) == 12 && s[0] == 0x41 && s[1] == 0 && s[2] == 0xD83D && s[3] == 0xDE00 && s[4] == 0x20AC && s[5] == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 16
_Static_assert(sizeof(U"\u00E9\0\U0001F600\u20AC") == 20, "U mixed array size");
int main(void)
{
    static const unsigned int s[] = U"\u00E9\0\U0001F600\u20AC";
    return (sizeof(s) == 20 && s[0] == 0xE9u && s[1] == 0u && s[2] == 0x1F600u && s[3] == 0x20ACu && s[4] == 0u) ? 0 : 1;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
