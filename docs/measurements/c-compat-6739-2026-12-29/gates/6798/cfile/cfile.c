// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// GNU17 source-information macro controls (#6798); compile as cfile.c.
#if !defined(BUSTER_CASE)
#error define BUSTER_CASE to 1..16
#elif BUSTER_CASE == 1
int main(void)
{
    const char *s = __FILE__;
    int i = 0;
    while (s[i] != 0 && s[i] == "cfile.c"[i])
        i += 1;
    return s[i] != "cfile.c"[i] || sizeof(__FILE__) != 8;
}
#elif BUSTER_CASE == 2
int main(void)
{
    const char *s = __FILE_NAME__;
    int i = 0;
    while (s[i] != 0 && s[i] == "cfile.c"[i])
        i += 1;
    return s[i] != "cfile.c"[i] || sizeof(__FILE_NAME__) != 8;
}
#elif BUSTER_CASE == 3
int main(void)
{
    const char *s = __BASE_FILE__;
    int i = 0;
    while (s[i] != 0 && s[i] == "cfile.c"[i])
        i += 1;
    return s[i] != "cfile.c"[i] || sizeof(__BASE_FILE__) != 8;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int level = __INCLUDE_LEVEL__;
    _Static_assert(__INCLUDE_LEVEL__ == 0, "include level at base file");
    return level != 0 || _Generic(__INCLUDE_LEVEL__, int: 0, default: 1) != 0;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int first = __LINE__;
    int second = __LINE__;
    return first <= 0 || second != first + 1;
}
#elif BUSTER_CASE == 6
#define CF_ID(x) x
#define CF_TWICE(x) CF_ID(CF_ID(x))
int main(void)
{
    const char *a = CF_TWICE(__FILE_NAME__), *b = CF_TWICE(__BASE_FILE__);
    const char *c = CF_TWICE(__FILE__); int i = 0;
    while (a[i] != 0 && b[i] == a[i] && c[i] == a[i] && a[i] == "cfile.c"[i])
        i += 1;
    return b[i] != a[i] || c[i] != a[i] || a[i] != "cfile.c"[i] || sizeof(CF_TWICE(__FILE__)) != 8;
}
#elif BUSTER_CASE == 7
#define CF_ID(x) x
#define CF_ADD1(x) ((x) + 1)
int main(void)
{
    int level = CF_ADD1(CF_ID(__INCLUDE_LEVEL__));
    int line = CF_ADD1(CF_ID(__LINE__)) - 1;
    int next = __LINE__;
    return level != 1 || line <= 0 || next != line + 1;
}
#elif BUSTER_CASE == 8
#define CF_S(x) #x
int main(void)
{
    const char *s = CF_S(__FILE__); int i = 0;
    while (s[i] != 0 && s[i] == "__FILE__"[i])
        i += 1;
    return s[i] != "__FILE__"[i] || sizeof(CF_S(__FILE_NAME__)) != 14 ||
        sizeof(CF_S(__BASE_FILE__)) != 14 || sizeof(CF_S(__TIMESTAMP__)) != 14 ||
        sizeof(CF_S(__INCLUDE_LEVEL__)) != 18 || sizeof(CF_S(__LINE__)) != 9;
}
#elif BUSTER_CASE == 9
#define CF_S(x) #x
#define CF_X(x) CF_S(x)
#line 500 "/cfile.c"
int main(void) {
    const char *f = CF_X(__FILE__), *n = CF_X(__FILE_NAME__), *l = CF_X(__LINE__); int i = 0, j = 0;
    while (f[i] != 0 && f[i] == "\"/cfile.c\""[i]) i += 1;
    while (l[j] != 0 && l[j] == "501"[j]) j += 1;
    return sizeof(CF_X(__FILE__)) != 11 || sizeof(CF_X(__FILE_NAME__)) != 10 ||
        f[i] != "\"/cfile.c\""[i] || n[0] != '"' || n[8] != '"' || n[9] != 0 || l[j] != "501"[j] || j != 3;
}
#elif BUSTER_CASE == 10
#line 410 "/opt/cfile/src/virtual-name.c"
int main(void)
{
    const char *s = __FILE__; int i = 0, line = __LINE__;
    while (s[i] != 0 && s[i] == "/opt/cfile/src/virtual-name.c"[i])
        i += 1;
    return s[i] != "/opt/cfile/src/virtual-name.c"[i] ||
        sizeof(__FILE__) != sizeof("/opt/cfile/src/virtual-name.c") || line != 412;
}
#elif BUSTER_CASE == 11
#line 77 "/opt/cfile/src/virtual/cfile.c"
int main(void)
{
    const char *name = __FILE_NAME__, *base = __BASE_FILE__; int i = 0, j = 0;
    while (name[i] != 0 && name[i] == "cfile.c"[i]) i += 1;
    if (name[i] != "cfile.c"[i] || sizeof(__FILE_NAME__) != 8) return 1;
    while (base[j] != 0 && base[j] == "cfile.c"[j]) j += 1;
    return base[j] != "cfile.c"[j] || sizeof(__BASE_FILE__) != 8;
}
#elif BUSTER_CASE == 12
int main(void)
{
    const char *s = __TIMESTAMP__;
    const char *p = "AAA AAA d9 99:99:99 9999";
    int i = 0;
    while (i < 24 && s[i] != 0 && (p[i] == 'A' ? ((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= 'a' && s[i] <= 'z')) :
           (p[i] == '9' ? (s[i] >= '0' && s[i] <= '9') : (p[i] == 'd' ? (s[i] == ' ' || (s[i] >= '0' && s[i] <= '9')) : (s[i] == p[i])))))
        i += 1;
    return sizeof(__TIMESTAMP__) != 25 || i != 24 || s[i] != 0;
}
#elif BUSTER_CASE == 13
#define CF_ID(x) x
#define CF_S(x) #x
#define CF_X(x) CF_S(x)
int main(void)
{
    const char *t = __TIMESTAMP__, *u = CF_ID(__TIMESTAMP__), *q = CF_X(__TIMESTAMP__); int i = 0;
    while (i < 24 && t[i] != 0 && t[i] == u[i] && q[i + 1] == t[i]) i += 1;
    return sizeof(CF_ID(__TIMESTAMP__)) != 25 || sizeof(CF_X(__TIMESTAMP__)) != 27 ||
        i != 24 || u[i] != 0 || q[0] != '"' || q[25] != '"' || q[26] != 0;
}
#elif BUSTER_CASE == 14
#line 120 "/opt/cfile/src/cond-file.c"
int main(void) {
#if __LINE__ != 121 || __INCLUDE_LEVEL__ != 0
    return 1;
#elif !defined(__FILE__) || !defined(__FILE_NAME__) || !defined(__BASE_FILE__) || !defined(__TIMESTAMP__)
    return 2;
#else
    return __LINE__ != 126;
#endif
}
#elif BUSTER_CASE == 15
#define CF_LINE(x) x
#line 300 "/opt/cfile/src/chain/cfile.c"
#line 200
int main(void) {
#if CF_LINE(__LINE__) != 201 || CF_LINE(__INCLUDE_LEVEL__) != 0
    return 1;
#else
    return __LINE__ != 204 || sizeof(__FILE__) != sizeof("/opt/cfile/src/chain/cfile.c") || sizeof(__FILE_NAME__) != sizeof("cfile.c") || __FILE__[0] != '/' || __FILE_NAME__[0] != 'c' || __FILE_NAME__[6] != 'c' || __FILE_NAME__[7] != 0;
#endif
}
#elif BUSTER_CASE == 16
_Static_assert(sizeof(__FILE__) == 8, "FILE length");
_Static_assert(sizeof(__FILE_NAME__) == 8, "FILE_NAME length");
_Static_assert(sizeof(__BASE_FILE__) == 8, "BASE_FILE length");
int main(void)
{
    return _Generic(&__FILE__, char (*)[8]: 0, default: 1) ||
        _Generic(&__FILE_NAME__, char (*)[8]: 0, default: 1) ||
        _Generic(&__BASE_FILE__, char (*)[8]: 0, default: 1);
}
#else
#error BUSTER_CASE must be 1..16
#endif
