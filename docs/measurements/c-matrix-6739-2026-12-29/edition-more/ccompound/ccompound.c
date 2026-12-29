// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// C99 compound literals and designated/nested initializers, one case per -DBUSTER_CASE=1..16.
#if BUSTER_CASE == 1
static int *file_values = (int[]){ 7, 9 };
int main(void)
{
    file_values[0] += 1;
    return !(file_values[0] == 8 && file_values[1] == 9);
}
#elif BUSTER_CASE == 2
int main(void)
{
    int *values = (int[]){ 2, 4, 6, 8 };
    return !(sizeof((int[]){ 2, 4, 6, 8 }) == 4 * sizeof(int) && values[0] == 2 && values[3] == 8);
}
#elif BUSTER_CASE == 3
int main(void)
{
    int *values = (int[]){ [3] = 9, [1] = 4 };
    return !(sizeof((int[]){ [3] = 9, [1] = 4 }) == 4 * sizeof(int) && values[0] == 0 && values[1] == 4 && values[2] == 0 && values[3] == 9);
}
#elif BUSTER_CASE == 4
int main(void)
{
    int *values = (int[]){ [2] = 5, 6 };
    return !(sizeof((int[]){ [2] = 5, 6 }) == 4 * sizeof(int) && values[0] == 0 && values[1] == 0 && values[2] == 5 && values[3] == 6);
}
#elif BUSTER_CASE == 5
struct Triple { int a; int b; int c; };
int main(void)
{
    struct Triple t = (struct Triple){ .c = 3, .a = 1 };
    return !(t.a == 1 && t.b == 0 && t.c == 3);
}
#elif BUSTER_CASE == 6
struct Point { int x; int y; };
struct Segment { struct Point a; struct Point b; };
int main(void)
{
    struct Segment s = (struct Segment){ { 1, 2 }, { 3, 4 } };
    return !(s.a.x == 1 && s.a.y == 2 && s.b.x == 3 && s.b.y == 4);
}
#elif BUSTER_CASE == 7
struct Row { int cells[3]; int tag; };
int main(void)
{
    struct Row r = (struct Row){ .cells[1] = 7, .tag = 9 };
    struct Row s = (struct Row){ .cells = { [2] = 5 } };
    return !(r.cells[0] == 0 && r.cells[1] == 7 && r.cells[2] == 0 && r.tag == 9 && s.cells[0] == 0 && s.cells[2] == 5 && s.tag == 0);
}
#elif BUSTER_CASE == 8
struct Box { int v[2]; int n; };
int main(void)
{
    int got = (struct Box){ .v = { 4, 6 }, .n = 5 }.v[1];
    int tag = ((struct Box){ .n = 9 }).n;
    return !(got == 6 && tag == 9);
}
#elif BUSTER_CASE == 9
int main(void)
{
    int *p = &(int){ 3 };
    *p += 4;
    return !(*p == 7 && ((int){ 1 } = 6) == 6);
}
#elif BUSTER_CASE == 10
int main(void)
{
    int *p, ok;
    {
        p = &(int){ 5 };
        *p += 2;
        ok = *p == 7;
    }
    return !ok;
}
#elif BUSTER_CASE == 11
static int sum3(const int *p)
{
    return p[0] + p[1] + p[2];
}
int main(void)
{
    return !(sum3((int[]){ 4, 5, 6 }) == 15 && sum3((const int[]){ 1, 2, 3 }) == 6);
}
#elif BUSTER_CASE == 12
struct Pair { int a; int b; };
static int bump(struct Pair *p)
{
    p->a += 2;
    return p->a + p->b;
}
int main(void)
{
    return !(bump(&(struct Pair){ .a = 3, .b = 4 }) == 9);
}
#elif BUSTER_CASE == 13
static int probe(int *outer)
{
    int *here = &(int){ 1 };
    return outer == 0 ? probe(here) : (*outer == 1 && here != outer);
}
int main(void)
{
    return !probe(0);
}
#elif BUSTER_CASE == 14
struct Box { int n; };
int main(void)
{
    int i, n = 0, total = 0;
    for (i = 0; i < 3; i += 1) { total += (struct Box){ .n = ++n }.n; }
    return !(total == 6 && n == 3);
}
#elif BUSTER_CASE == 15
int main(void)
{
    int calls = 0;
    return !(sizeof((int[]){ calls++ }) == sizeof(int) && calls == 0);
}
#elif BUSTER_CASE == 16
struct Pair { int a; int b; };
int main(void)
{
    struct Pair p = (struct Pair){ .a = 1, .b = 2, .a = 3, .b = 4 };
    int *a = (int[]){ [1] = 5, [0] = 6, [1] = 7 };
    return !(p.a == 3 && p.b == 4 && sizeof((int[]){ [1] = 5, [0] = 6, [1] = 7 }) == 2 * sizeof(int) && a[0] == 6 && a[1] == 7);
}
#else
#error "define BUSTER_CASE from 1 through 16"
#endif
