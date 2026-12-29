/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/*
 * Standalone C90 narrow string-literal controls for issue 6739.
 * Select one case with -DBUSTER_CASE=1 through -DBUSTER_CASE=16.
 */
#if !defined(BUSTER_CASE)
#error BUSTER_CASE must be defined to a value from 1 to 16
#elif BUSTER_CASE == 1
int main(void)
{
    const char *p = "abc";
    return !(p[0] == 'a' && p[1] == 'b' && p[2] == 'c' &&
             p[3] == '\0');
}
#elif BUSTER_CASE == 2
int main(void)
{
    char a[] = "\\\'\"\?\a\b\f\n\r\t\v";
    return !(sizeof a == 12 && a[0] == '\\' && a[1] == '\'' &&
             a[2] == '"' && a[3] == '?' && a[4] == 7 && a[5] == 8 &&
             a[6] == 12 && a[7] == 10 && a[8] == 13 && a[9] == 9 &&
             a[10] == 11 && a[11] == '\0');
}
#elif BUSTER_CASE == 3
int main(void)
{
    char a[] = "\7\77\1011";
    return !(sizeof a == 5 && a[0] == 7 && a[1] == 63 &&
             a[2] == 65 && a[3] == '1' && a[4] == '\0');
}
#elif BUSTER_CASE == 4
int main(void)
{
    char a[] = "\x41" "B" "\x43" "4";
    return !(sizeof a == 5 && a[0] == 'A' && a[1] == 'B' &&
             a[2] == 'C' && a[3] == '4' && a[4] == '\0');
}
#elif BUSTER_CASE == 5
int main(void)
{
    char a[] = "ab"
               "cd"
               "ef";
    return !(sizeof a == 7 && a[0] == 'a' && a[1] == 'b' &&
             a[2] == 'c' && a[3] == 'd' && a[4] == 'e' &&
             a[5] == 'f' && a[6] == '\0');
}
#elif BUSTER_CASE == 6
int main(void)
{
    char a[] = "ab" /* joined
                      across a comment */ "cd";
    return !(sizeof a == 5 && a[0] == 'a' && a[1] == 'b' &&
             a[2] == 'c' && a[3] == 'd' && a[4] == '\0');
}
#elif BUSTER_CASE == 7
int main(void)
{
    char a[] = "AB\
CD";
    return !(sizeof a == 5 && a[0] == 'A' && a[1] == 'B' &&
             a[2] == 'C' && a[3] == 'D' && a[4] == '\0');
}
#elif BUSTER_CASE == 8
int main(void)
{
    char a[] = "a\0b";
    return !(sizeof a == 4 && a[0] == 'a' && a[1] == '\0' &&
             a[2] == 'b' && a[3] == '\0');
}
#elif BUSTER_CASE == 9
int main(void)
{
    char a[] = "hello";
    return !(sizeof("hello") == 6 && sizeof a == 6 &&
             a[0] == 'h' && a[4] == 'o' && a[5] == '\0');
}
#elif BUSTER_CASE == 10
int main(void)
{
    char a[3] = "abc";
    return !(sizeof a == 3 && a[0] == 'a' &&
             a[1] == 'b' && a[2] == 'c');
}
#elif BUSTER_CASE == 11
int main(void)
{
    char m[2][3] = { "ab", "cde" };
    return !(sizeof m == 6 && m[0][0] == 'a' && m[0][1] == 'b' &&
             m[0][2] == '\0' && m[1][0] == 'c' && m[1][1] == 'd' &&
             m[1][2] == 'e');
}
#elif BUSTER_CASE == 12
int main(void)
{
    struct S { char a[3]; char b[2]; } s = { "hi", "ok" };
    return !(s.a[0] == 'h' && s.a[1] == 'i' && s.a[2] == '\0' &&
             s.b[0] == 'o' && s.b[1] == 'k');
}
#elif BUSTER_CASE == 13
int main(void)
{
    return !('\101' == 'A' && '\x42' == 'B' && '\0' == 0 &&
             '\n' == 10 && '\\' == 92 && '\'' == 39 &&
             '\"' == 34 && '\?' == 63);
}
#elif BUSTER_CASE == 14
int main(void)
{
    char a[] = "abc";
    a[1] = 'Z';
    return !(a[0] == 'a' && a[1] == 'Z' && a[2] == 'c' &&
             a[3] == '\0');
}
#elif BUSTER_CASE == 15
int main(void)
{
    char a[] = "\\" "n" "\101" "1";
    return !(sizeof a == 5 && a[0] == '\\' && a[1] == 'n' &&
             a[2] == 'A' && a[3] == '1' && a[4] == '\0');
}
#elif BUSTER_CASE == 16
int main(void)
{
    char a[] = "" "x" "" "y" "";
    return !(sizeof a == 3 && a[0] == 'x' && a[1] == 'y' &&
             a[2] == '\0');
}
#else
#error BUSTER_CASE must be a value from 1 to 16
#endif
