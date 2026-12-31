/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
#include <string.h>

#if BUSTER_CASE == 1
int main(void)
{
    const char s[] = "hello";
    const char empty[] = "";
    return (strlen(s) == 5 && strlen("abc") == 3 &&
        strlen(empty) == 0 && strlen("") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    char buf[] = "banana";
    char *p = strchr(buf, 'n');
    char *end = strchr(buf, '\0');
    return (p == buf + 2 && end == buf + 6 &&
        strchr(buf, 'z') == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    char buf[] = "abacaba";
    char *p = strrchr(buf, 'a');
    char *end = strrchr(buf, '\0');
    return (p == buf + 6 && end == buf + 7 &&
        strrchr(buf, 'z') == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 4
int main(void)
{
    const char a[] = "abc-one";
    const char b[] = "abc-two";
    return (strncmp(a, b, 4) == 0 && strncmp(a, b, 5) != 0 &&
        strncmp("same", "same", 4) == 0 && strncmp(a, b, 0) == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 5
int main(void)
{
    const char a[] = "ab";
    const char b[] = "abc";
    return (strncmp(a, b, 2) == 0 && strncmp(a, b, 3) != 0 &&
        strncmp("", b, 3) != 0 && strncmp("", "", 1) == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    char s[] = "aabbccd";
    return (strspn(s, "ab") == 4 && strspn(s, "abc") == 6 &&
        strspn(s, "") == 0 && strspn("", "ab") == 0 &&
        strspn(s, "xyz") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    char s[] = "abc:def";
    return (strcspn(s, ":") == 3 && strcspn(s, "xyz") == 7 &&
        strcspn(s, "") == 7 && strcspn("", ":") == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 8
int main(void)
{
    char s[] = "hello world";
    char *p = strpbrk(s, "ow");
    return (p == s + 4 && strpbrk(s, "xyz") == NULL &&
        strpbrk("", "a") == NULL && strpbrk(s, "") == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    char s[] = "xxababcyy";
    char *p = strstr(s, "ab");
    return (p == s + 2 && strstr(s, "abc") == s + 4 &&
        strstr(s, "zz") == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    char s[] = "abc";
    char *p = strstr(s, "");
    return (p == s && strstr(s, "abcd") == NULL &&
        strstr("", "") != NULL && strstr("", "a") == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    const unsigned char s[] = { 'a', 'b', 0, 'c', 'b' };
    const void *p1 = memchr(s, 0, sizeof s);
    const void *p2 = memchr(s, 'b', 3);
    return (p1 == s + 2 && p2 == s + 1 &&
        memchr(s, 'c', 3) == NULL && memchr(s, 'b', 0) == NULL) ? 0 : 1;
}
#elif BUSTER_CASE == 12
int main(void)
{
    const unsigned char a[] = { 1, 2, 0, 4 };
    const unsigned char b[] = { 1, 2, 0, 5 };
    const unsigned char c[] = { 1, 2, 0, 4 };
    return (memcmp(a, b, 3) == 0 && memcmp(a, b, 4) != 0 &&
        memcmp(a, c, sizeof a) == 0 && memcmp(a, b, 0) == 0) ? 0 : 1;
}
#elif BUSTER_CASE == 13
int main(void)
{
    char buf[] = "abcdef";
    void *p = memmove(buf + 2, buf, 4);
    return (p == buf + 2 && buf[0] == 'a' && buf[1] == 'b' &&
        buf[2] == 'a' && buf[3] == 'b' && buf[4] == 'c' &&
        buf[5] == 'd' && buf[6] == '\0') ? 0 : 1;
}
#elif BUSTER_CASE == 14
int main(void)
{
    char buf[] = "abcdef";
    void *p = memmove(buf, buf + 2, 4);
    return (p == buf && buf[0] == 'c' && buf[1] == 'd' && buf[2] == 'e' &&
        buf[3] == 'f' && buf[4] == 'e' && buf[5] == 'f' &&
        buf[6] == '\0') ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    const char src[] = { 'a', 'b', '\0', 'd' };
    char dst[] = { 'x', 'x', 'x', 'x' };
    void *p = memcpy(dst, src, sizeof dst);
    return (p == dst && dst[0] == 'a' && dst[1] == 'b' &&
        dst[2] == '\0' && dst[3] == 'd') ? 0 : 1;
}
#elif BUSTER_CASE == 16
int main(void)
{
    char dst[] = "keep";
    void *p = memcpy(dst, "xxxx", 0);
    void *q = memmove(dst, "yyyy", 0);
    return (p == dst && q == dst && dst[0] == 'k' && dst[1] == 'e' &&
        dst[2] == 'e' && dst[3] == 'p' && dst[4] == '\0') ? 0 : 1;
}
#else
#error BUSTER_CASE must be defined to an integer from 1 to 16
#endif
