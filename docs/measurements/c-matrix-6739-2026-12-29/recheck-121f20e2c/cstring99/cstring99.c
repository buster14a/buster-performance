// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C99 <string.h> differential controls for Linux x86-64 (LP64).
 * Compile with -DBUSTER_CASE=N for N in 1..16; exit status 0 means pass.
 */

#include <string.h>

#if !defined(BUSTER_CASE)
#error "define BUSTER_CASE to an integer from 1 through 16"
#elif BUSTER_CASE == 1
typedef void *restrict Dst;
typedef const void *restrict Src;
static char buf[8];
int main(void)
{
    Dst dst = buf;
    Src src = "abc";
    return memcpy(dst, src, 4) == dst && memcmp(dst, src, 4) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 2
typedef char *restrict Str;
typedef const char *restrict CStr;
static char buf[8];
int main(void)
{
    Str dst = buf;
    CStr src = "abc";
    return strcpy(dst, src) == dst && strcmp(dst, src) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 3
typedef char *restrict Str;
static char buf[8];
int main(void)
{
    Str dst = buf;
    return strncpy(dst, "abcdef", 4) == dst && memcmp(dst, "abcd", 4) == 0
        && strncpy(dst, "xy", 5) == dst && memcmp(dst, "xy\0\0\0", 5) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 4
typedef char *restrict Str;
static char buf[16] = "ab";
int main(void)
{
    Str dst = buf;
    return strcat(dst, "cd") == dst && strncat(dst, "efgh", 2) == dst
        && strcmp(dst, "abcdef") == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 5
static char buf[] = "abcdef";
int main(void)
{
    return memmove(buf + 2, buf, 4) == buf + 2 && memcmp(buf, "ababcd", 7) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 6
static char buf[] = "abcdef";
int main(void)
{
    return memmove(buf, buf + 2, 5) == buf && memcmp(buf, "cdef", 5) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 7
static const char a[] = "abc";
static const char b[] = "abd";
int main(void)
{
    return memcmp(a, b, 2) == 0 && memcmp(a, b, 3) < 0 && strcmp(a, b) < 0
        && strncmp(a, b, 2) == 0 && strncmp(a, b, 3) < 0 ? 0 : 1;
}
#elif BUSTER_CASE == 8
static const char buf[] = "abc\0d";
int main(void)
{
    return memchr(buf, 'c', sizeof buf) == buf + 2
        && memchr(buf, '\0', sizeof buf) == buf + 3
        && memchr(buf, 'z', sizeof buf) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 9
static unsigned char buf[8];
int main(void)
{
    unsigned char *p = memset(buf, 0x5a, sizeof buf);
    return p == buf && memcmp(buf, "\x5a\x5a\x5a\x5a\x5a\x5a\x5a\x5a", sizeof buf) == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 10
static const char buf[] = "abc\0def";
int main(void)
{
    return strlen(buf) == 3 && strlen("") == 0 && strlen("x") == 1 ? 0 : 1;
}
#elif BUSTER_CASE == 11
static char buf[] = "banana";
int main(void)
{
    return strchr(buf, 'a') == buf + 1 && strchr(buf, 'n') == buf + 2
        && strchr(buf, '\0') == buf + 6 && strchr(buf, 'z') == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 12
static char buf[] = "banana";
int main(void)
{
    return strrchr(buf, 'a') == buf + 5 && strrchr(buf, 'b') == buf
        && strrchr(buf, '\0') == buf + 6 && strrchr(buf, 'z') == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 13
static const char buf[] = "aaabbbccc";
int main(void)
{
    return strspn(buf, "ab") == 6 && strspn(buf, "c") == 0
        && strspn("xyz", "") == 0 && strspn("", "abc") == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 14
static const char buf[] = "hello world";
int main(void)
{
    return strcspn(buf, " ") == 5 && strcspn(buf, "w") == 6
        && strcspn(buf, "xyz") == 11 && strcspn(buf, "h") == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 15
static char buf[] = "hello world";
int main(void)
{
    return strpbrk(buf, "ow") == buf + 4 && strpbrk(buf, "d!") == buf + 10
        && strpbrk(buf, "xyz") == 0 && strpbrk(buf, "") == 0 ? 0 : 1;
}
#elif BUSTER_CASE == 16
static char buf[] = "abababc";
int main(void)
{
    return strstr(buf, "abc") == buf + 4 && strstr(buf, "bab") == buf + 1
        && strstr(buf, "") == buf && strstr(buf, "xyz") == 0 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be an integer from 1 through 16"
#endif
