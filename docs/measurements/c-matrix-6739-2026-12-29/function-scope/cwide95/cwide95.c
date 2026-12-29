/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */

#include <stddef.h>
#include <wchar.h>
#include <wctype.h>

#if BUSTER_CASE == 1
int main(void)
{
    return !(sizeof(wchar_t) == 4 && sizeof(wint_t) == 4
        && sizeof(L'a') == sizeof(wchar_t)
        && sizeof(L"ab") == 3 * sizeof(wchar_t));
}
#elif BUSTER_CASE == 2
int main(void)
{
    wchar_t s[] = L"ab\0cd";
    return !(wcslen(L"") == 0 && wcslen(L"a") == 1
        && wcslen(L"abc") == 3 && wcslen(s) == 2);
}
#elif BUSTER_CASE == 3
int main(void)
{
    return !(wcscmp(L"abc", L"abc") == 0
        && wcscmp(L"abc", L"abd") < 0
        && wcscmp(L"abd", L"abc") > 0
        && wcscmp(L"ab", L"abc") < 0);
}
#elif BUSTER_CASE == 4
int main(void)
{
    wchar_t s[] = L"abca";
    return !(wcschr(s, L'a') == s && wcschr(s, L'c') == s + 2
        && wcschr(s, L'\0') == s + 4 && wcschr(s, L'z') == NULL);
}
#elif BUSTER_CASE == 5
int main(void)
{
    wchar_t s[] = L"abac";
    return !(wmemchr(s, L'a', 4) == s && wmemchr(s, L'b', 4) == s + 1
        && wmemchr(s, L'c', 4) == s + 3 && wmemchr(s, L'\0', 4) == NULL
        && wmemchr(s, L'\0', 5) == s + 4 && wmemchr(s, L'z', 5) == NULL);
}
#elif BUSTER_CASE == 6
int main(void)
{
    wchar_t s[5] = L"1234";
    wchar_t *p = wmemset(s, L'x', 2);
    wchar_t *q = wmemset(s, L'y', 0);
    return !(p == s && q == s && s[0] == L'x' && s[1] == L'x'
        && s[2] == L'3' && s[3] == L'4' && s[4] == L'\0');
}
#elif BUSTER_CASE == 7
int main(void)
{
    wchar_t s[8] = L"keepx";
    wchar_t *p = wcscpy(s, L"abc");
    return !(p == s && s[0] == L'a' && s[1] == L'b' && s[2] == L'c'
        && s[3] == L'\0' && s[4] == L'x' && s[5] == L'\0');
}
#elif BUSTER_CASE == 8
int main(void)
{
    wchar_t a[6] = L"xxxxx";
    wchar_t b[4] = L"qqqq";
    wchar_t *pa = wcsncpy(a, L"ab", 5);
    wchar_t *pb = wcsncpy(b, L"wxyz", 3);
    return !(pa == a && wcscmp(a, L"ab") == 0 && a[3] == L'\0' && a[4] == L'\0'
        && pb == b && b[0] == L'w' && b[1] == L'x' && b[2] == L'y' && b[3] == L'q');
}
#elif BUSTER_CASE == 9
int main(void)
{
    wchar_t s[8] = L"ab";
    wchar_t *p = wcscat(s, L"cd");
    return !(p == s && s[0] == L'a' && s[1] == L'b' && s[2] == L'c'
        && s[3] == L'd' && s[4] == L'\0' && s[5] == L'\0');
}
#elif BUSTER_CASE == 10
int main(void)
{
    wchar_t s[8] = L"ab";
    wchar_t *p = wcsncat(s, L"cdef", 2);
    return !(p == s && s[0] == L'a' && s[1] == L'b' && s[2] == L'c'
        && s[3] == L'd' && s[4] == L'\0' && s[5] == L'\0');
}
#elif BUSTER_CASE == 11
int main(void)
{
    return !(wcsncmp(L"abc", L"abc", 3) == 0
        && wcsncmp(L"abc", L"abd", 2) == 0
        && wcsncmp(L"abc", L"abd", 3) < 0
        && wcsncmp(L"abd", L"abc", 3) > 0);
}
#elif BUSTER_CASE == 12
int main(void)
{
    wchar_t s[] = L"abca";
    return !(wcsrchr(s, L'a') == s + 3 && wcsrchr(s, L'b') == s + 1
        && wcsrchr(s, L'\0') == s + 4 && wcsrchr(s, L'z') == NULL);
}
#elif BUSTER_CASE == 13
int main(void)
{
    return !(iswalpha(L'a') != 0 && iswalpha(L'Z') != 0
        && iswalpha(L'0') == 0 && iswalpha(L' ') == 0
        && iswalpha(L'_') == 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    return !(iswdigit(L'0') != 0 && iswdigit(L'9') != 0
        && iswdigit(L'a') == 0 && iswdigit(L' ') == 0
        && iswdigit(L'5') != 0);
}
#elif BUSTER_CASE == 15
int main(void)
{
    return !(towlower(L'A') == L'a' && towlower(L'Z') == L'z'
        && towlower(L'a') == L'a' && towlower(L'5') == L'5');
}
#elif BUSTER_CASE == 16
int main(void)
{
    return !(towupper(L'a') == L'A' && towupper(L'z') == L'Z'
        && towupper(L'A') == L'A' && towupper(L'5') == L'5');
}
#else
#error BUSTER_CASE must be between 1 and 16
#endif
