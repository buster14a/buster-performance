/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md. */
/* ISO C90 statement control-flow controls; build with -DBUSTER_CASE=1..16. */

#if !defined(BUSTER_CASE)
#error "BUSTER_CASE must be defined to 1..16"
#elif BUSTER_CASE == 1 /* if/else binding */
int main(void)
{
    int a = 1, b = 0, r = 0;
    if (a)
        if (b) r = 1;
        else r = 2;
    return r != 2;
}
#elif BUSTER_CASE == 2 /* dangling else clarified with braces */
int main(void)
{
    int a = 1, b = 0, c = 0, r = 0;
    if (a) {
        if (b) r = 1;
        else r = 2;
    }
    if (c) { if (a) r = 3; } else { r += 4; }
    return r != 6;
}
#elif BUSTER_CASE == 3 /* switch on promoted signed char */
int main(void)
{
    signed char c = -1;
    int r = 0;
    switch (c) {
    case -1: r = 3; break;
    case 255: r = 5; break;
    }
    return r != 3;
}
#elif BUSTER_CASE == 4 /* switch on enum */
int main(void)
{
    enum E { NEG = -4, POS = 6 } e = POS;
    int r = 0;
    switch (e) {
    case NEG: r = 1; break;
    case POS: r = 2; break;
    }
    return r != 2;
}
#elif BUSTER_CASE == 5 /* deliberate fallthrough */
int main(void)
{
    int x = 2, r = 0;
    switch (x) {
    case 2: r += 2;
    case 3: r += 4; break;
    default: r += 8;
    }
    return r != 6;
}
#elif BUSTER_CASE == 6 /* nested switch in loop */
int main(void)
{
    int i, r = 0;
    for (i = 0; i < 3; ++i) switch (i) {
        case 0: r += 1; break;
        case 1: r += 10; break;
        default: r += 100; break;
    }
    return r != 111;
}
#elif BUSTER_CASE == 7 /* break exits loop */
int main(void)
{
    int i = 0, j;
    for (j = 0; j < 5; ++j) {
        if (j == 3) break;
        i += 2;
    }
    return j != 3 || i != 6;
}
#elif BUSTER_CASE == 8 /* continue skips rest of iteration */
int main(void)
{
    int i = 0, r = 0;
    while (i < 5) {
        i += 1;
        if (i == 2) continue;
        r += i;
    }
    return r != 13 || i != 5;
}
#elif BUSTER_CASE == 9 /* goto within a block */
int main(void)
{
    int r = 0;
    { int x = 2;
        goto inner;
        r = 9;
    inner: r += x;
    }
    return r != 2;
}
#elif BUSTER_CASE == 10 /* goto out of a block */
int main(void)
{
    int r = 0;
    { int x = 3;
        r = x;
        goto out;
    }
    r = 9;
out: return r != 3;
}
#elif BUSTER_CASE == 11 /* labels and null statements */
int main(void)
{
    int r = 0;
    ;
    goto next;
    r = 9;
next: ;
    r += 2;
    return r != 2;
}
#elif BUSTER_CASE == 12 /* while sequence point */
int main(void)
{
    int i = 0, r = 0;
    while (i++ < 3)
        r += i;
    return r != 6 || i != 4;
}
#elif BUSTER_CASE == 13 /* do-while sequence points */
int main(void)
{
    int i = 0, r = 0;
    do r += ++i; while (i < 3);
    do r += 10; while (0);
    return r != 16 || i != 3;
}
#elif BUSTER_CASE == 14 /* for sequence points */
int main(void)
{
    int i = 0, r = 0;
    for (; i < 4; ++i)
        r += ++i;
    return r != 4 || i != 4;
}
#elif BUSTER_CASE == 15 /* comma expressions in for clauses */
int main(void)
{
    int i, j, r = 0;
    for (i = 0, j = 3; i < j; ++i, --j)
        r += i + j;
    return r != 6 || i != 2 || j != 1;
}
#elif BUSTER_CASE == 16 /* comma expressions in loop conditions */
int main(void)
{
    int i = 0, j = 0, r = 0;
    while (++i, i < 3)
        r += i;
    for (j = 0; j++, j < 3; )
        r += j + 10;
    return r != 26 || i != 3 || j != 3;
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
