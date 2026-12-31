/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 <ctype.h> controls selected by BUSTER_CASE=1..16 (#6739). */
#include <ctype.h>

#if BUSTER_CASE == 1
int main(void)
{
    int ok = isalnum('A') != 0 && isalnum('z') != 0 && isalnum('0') != 0 && isalnum('9') != 0;
    ok = ok && (isalnum)('A') != 0 && (isalnum)('z') != 0 && (isalnum)('0') != 0 && (isalnum)('9') != 0;
    ok = ok && isalnum(' ') == 0 && isalnum('!') == 0 && isalnum('\t') == 0;
    ok = ok && (isalnum)(' ') == 0 && (isalnum)('!') == 0 && (isalnum)('\t') == 0;
    return !ok;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int ok = isalpha('A') != 0 && isalpha('m') != 0 && isalpha('Z') != 0;
    ok = ok && (isalpha)('A') != 0 && (isalpha)('m') != 0 && (isalpha)('Z') != 0;
    ok = ok && isalpha('7') == 0 && isalpha('!') == 0 && isalpha(' ') == 0;
    ok = ok && (isalpha)('7') == 0 && (isalpha)('!') == 0 && (isalpha)(' ') == 0;
    return !ok;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int ok = iscntrl('\0') != 0 && iscntrl('\t') != 0 && iscntrl('\n') != 0 && iscntrl((unsigned char)0x7f) != 0;
    ok = ok && (iscntrl)('\0') != 0 && (iscntrl)('\t') != 0 && (iscntrl)('\n') != 0 && (iscntrl)((unsigned char)0x7f) != 0;
    ok = ok && iscntrl(' ') == 0 && iscntrl('A') == 0 && iscntrl('0') == 0;
    ok = ok && (iscntrl)(' ') == 0 && (iscntrl)('A') == 0 && (iscntrl)('0') == 0;
    return !ok;
}
#elif BUSTER_CASE == 4
int main(void)
{
    int ok = isdigit('0') != 0 && isdigit('5') != 0 && isdigit('9') != 0;
    ok = ok && (isdigit)('0') != 0 && (isdigit)('5') != 0 && (isdigit)('9') != 0;
    ok = ok && isdigit('A') == 0 && isdigit('a') == 0 && isdigit('!') == 0;
    ok = ok && (isdigit)('A') == 0 && (isdigit)('a') == 0 && (isdigit)('!') == 0;
    return !ok;
}
#elif BUSTER_CASE == 5
int main(void)
{
    int ok = isgraph('!') != 0 && isgraph('A') != 0 && isgraph('9') != 0 && isgraph('~') != 0;
    ok = ok && (isgraph)('!') != 0 && (isgraph)('A') != 0 && (isgraph)('9') != 0 && (isgraph)('~') != 0;
    ok = ok && isgraph(' ') == 0 && isgraph('\t') == 0 && isgraph('\0') == 0;
    ok = ok && (isgraph)(' ') == 0 && (isgraph)('\t') == 0 && (isgraph)('\0') == 0;
    return !ok;
}
#elif BUSTER_CASE == 6
int main(void)
{
    int ok = islower('a') != 0 && islower('m') != 0 && islower('z') != 0;
    ok = ok && (islower)('a') != 0 && (islower)('m') != 0 && (islower)('z') != 0;
    ok = ok && islower('A') == 0 && islower('Z') == 0 && islower('0') == 0 && islower('!') == 0;
    ok = ok && (islower)('A') == 0 && (islower)('Z') == 0 && (islower)('0') == 0 && (islower)('!') == 0;
    return !ok;
}
#elif BUSTER_CASE == 7
int main(void)
{
    int ok = isprint(' ') != 0 && isprint('!') != 0 && isprint('A') != 0 && isprint('~') != 0;
    ok = ok && (isprint)(' ') != 0 && (isprint)('!') != 0 && (isprint)('A') != 0 && (isprint)('~') != 0;
    ok = ok && isprint('\t') == 0 && isprint('\0') == 0 && isprint((unsigned char)0x7f) == 0;
    ok = ok && (isprint)('\t') == 0 && (isprint)('\0') == 0 && (isprint)((unsigned char)0x7f) == 0;
    return !ok;
}
#elif BUSTER_CASE == 8
int main(void)
{
    int ok = ispunct('!') != 0 && ispunct('#') != 0 && ispunct('~') != 0;
    ok = ok && (ispunct)('!') != 0 && (ispunct)('#') != 0 && (ispunct)('~') != 0;
    ok = ok && ispunct('A') == 0 && ispunct('z') == 0 && ispunct('0') == 0 && ispunct(' ') == 0;
    ok = ok && (ispunct)('A') == 0 && (ispunct)('z') == 0 && (ispunct)('0') == 0 && (ispunct)(' ') == 0;
    return !ok;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int ok = isspace(' ') != 0 && isspace('\t') != 0 && isspace('\n') != 0 && isspace('\v') != 0 && isspace('\f') != 0 && isspace('\r') != 0;
    ok = ok && (isspace)(' ') != 0 && (isspace)('\t') != 0 && (isspace)('\n') != 0 && (isspace)('\v') != 0 && (isspace)('\f') != 0 && (isspace)('\r') != 0;
    ok = ok && isspace('A') == 0 && isspace('0') == 0 && isspace('!') == 0;
    ok = ok && (isspace)('A') == 0 && (isspace)('0') == 0 && (isspace)('!') == 0;
    return !ok;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int ok = isupper('A') != 0 && isupper('M') != 0 && isupper('Z') != 0;
    ok = ok && (isupper)('A') != 0 && (isupper)('M') != 0 && (isupper)('Z') != 0;
    ok = ok && isupper('a') == 0 && isupper('z') == 0 && isupper('0') == 0 && isupper('!') == 0;
    ok = ok && (isupper)('a') == 0 && (isupper)('z') == 0 && (isupper)('0') == 0 && (isupper)('!') == 0;
    return !ok;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int ok = isxdigit('0') != 0 && isxdigit('9') != 0 && isxdigit('a') != 0 && isxdigit('f') != 0 && isxdigit('A') != 0 && isxdigit('F') != 0;
    ok = ok && (isxdigit)('0') != 0 && (isxdigit)('9') != 0 && (isxdigit)('a') != 0 && (isxdigit)('f') != 0 && (isxdigit)('A') != 0 && (isxdigit)('F') != 0;
    ok = ok && isxdigit('g') == 0 && isxdigit('G') == 0 && isxdigit('!') == 0 && isxdigit(' ') == 0;
    ok = ok && (isxdigit)('g') == 0 && (isxdigit)('G') == 0 && (isxdigit)('!') == 0 && (isxdigit)(' ') == 0;
    return !ok;
}
#elif BUSTER_CASE == 12
int main(void)
{
    int ok = tolower('A') == 'a' && tolower('M') == 'm' && tolower('Z') == 'z';
    ok = ok && (tolower)('A') == 'a' && (tolower)('M') == 'm' && (tolower)('Z') == 'z';
    ok = ok && tolower('a') == 'a' && tolower('0') == '0' && tolower('!') == '!';
    ok = ok && (tolower)('a') == 'a' && (tolower)('0') == '0' && (tolower)('!') == '!';
    return !ok;
}
#elif BUSTER_CASE == 13
int main(void)
{
    int ok = toupper('a') == 'A' && toupper('m') == 'M' && toupper('z') == 'Z';
    ok = ok && (toupper)('a') == 'A' && (toupper)('m') == 'M' && (toupper)('z') == 'Z';
    ok = ok && toupper('A') == 'A' && toupper('0') == '0' && toupper('!') == '!';
    ok = ok && (toupper)('A') == 'A' && (toupper)('0') == '0' && (toupper)('!') == '!';
    return !ok;
}
#elif BUSTER_CASE == 14
int main(void)
{
    int i = 0;
    int ok = isalnum((i++, 'A')) != 0 && isalpha((i++, 'a')) != 0 && iscntrl((i++, '\t')) != 0 && isdigit((i++, '7')) != 0 && isgraph((i++, '!')) != 0 && islower((i++, 'z')) != 0;
    ok = ok && isprint((i++, ' ')) != 0 && ispunct((i++, '#')) != 0 && isspace((i++, '\n')) != 0 && isupper((i++, 'Z')) != 0 && isxdigit((i++, '9')) != 0;
    return !(ok && i == 11);
}
#elif BUSTER_CASE == 15
int main(void)
{
    int i = 0;
    int lower = tolower((i++, 'Q'));
    int upper = toupper((i++, 'q'));
    return !(lower == 'q' && upper == 'Q' && i == 2);
}
#elif BUSTER_CASE == 16
int main(void)
{
    unsigned char c = (unsigned char)0x80;
    int ok = c == 0x80 && isalnum(c) == 0 && isalpha(c) == 0 && iscntrl(c) == 0 && isdigit(c) == 0 && isgraph(c) == 0;
    ok = ok && islower(c) == 0 && isprint(c) == 0 && ispunct(c) == 0 && isspace(c) == 0 && isupper(c) == 0 && isxdigit(c) == 0;
    ok = ok && (isalpha)(c) == 0 && (isprint)(c) == 0 && (iscntrl)(c) == 0;
    ok = ok && tolower(c) == 0x80 && toupper(c) == 0x80 && (tolower)(c) == 0x80 && (toupper)(c) == 0x80;
    return !ok;
}
#else
#error BUSTER_CASE must be in 1..16
#endif
