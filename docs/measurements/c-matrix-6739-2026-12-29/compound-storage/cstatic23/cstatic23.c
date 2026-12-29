// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
// Supplemental differential controls for C23 storage-class specifiers in
// compound literals (#6739). Select one case with -DBUSTER_CASE=1..16.

#if BUSTER_CASE == 1
int main(void)
{
    int *p = &(static int){ 23 };
    *p += 19;
    return *p == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 2
int main(void)
{
    int (*a)[4] = &(static int[]){ 3, 5, 8, 13 };
    return sizeof(*a) == 4 * sizeof(int) && (*a)[0] == 3 && (*a)[1] == 5 && (*a)[2] == 8 && (*a)[3] == 13 ? 0 : 1;
}
#elif BUSTER_CASE == 3
int main(void)
{
    int *a = (static int[5]){ [1] = 4, [4] = 9 };
    return a[0] == 0 && a[1] == 4 && a[2] == 0 && a[3] == 0 && a[4] == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 4
struct Pair
{
    int x;
    int y;
};
int main(void)
{
    struct Pair *p = &(static struct Pair){ .y = 7, .x = 3 };
    return p->x == 3 && p->y == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 5
struct Box
{
    int a;
    int b[2];
};
int main(void)
{
    static struct Box *q = &(static struct Box){ .a = 1, .b = { 2, 3 } };
    return q->a == 1 && q->b[0] == 2 && q->b[1] == 3 ? 0 : 1;
}
#elif BUSTER_CASE == 6
int main(void)
{
    const int *p = &(const int){ 31 };
    return _Generic(&(const int){ 31 }, const int *: 1, default: 0) && *p == 31 ? 0 : 1;
}
#elif BUSTER_CASE == 7
int main(void)
{
    const int (*p)[3] = &(static const int[3]){ 4, 6, 9 };
    return _Generic(&(static const int[3]){ 4, 6, 9 }, const int (*)[3]: 1, default: 0)
        && (*p)[0] == 4 && (*p)[1] == 6 && (*p)[2] == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 8
struct Pair
{
    int x;
    int y;
};
int main(void)
{
    const struct Pair *p = &(static const struct Pair){ .x = 11, .y = 13 };
    return _Generic(&(static const struct Pair){ .x = 11, .y = 13 }, const struct Pair *: 1, default: 0) && p->x == 11 && p->y == 13 ? 0 : 1;
}
#elif BUSTER_CASE == 9
int main(void)
{
    int *p[2], ok = 1;
    for (int i = 0; i < 2; i += 1)
    {
        p[i] = &(static int){ 7 };
        ok = ok && (i == 0 ? (*p[i] = 9) == 9 : *p[i] == 9);
    }
    return ok && p[0] == p[1] ? 0 : 1;
}
#elif BUSTER_CASE == 10
int main(void)
{
    int *p[2], ok = 1;
    for (int i = 0; i < 2; i += 1)
    {
        p[i] = (static int[2]){ 4, 6 };
        ok = ok && (i == 0 ? (p[i][0] = 5) == 5 : (p[i][0] == 5 && p[i][1] == 6));
    }
    return ok && p[0] == p[1] ? 0 : 1;
}
#elif BUSTER_CASE == 11
int main(void)
{
    int *a = &(static int){ 7 };
    int *b = &(static int){ 7 };
    *a = 9;
    return *a == 9 && *b == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 12
static const int *const p = &(constexpr int){ 7 };
_Static_assert(((constexpr int){ 40 + 2 }) == 42, "constexpr scalar");
int main(void)
{
    return *p == 7 ? 0 : 1;
}
#elif BUSTER_CASE == 13
static const int *const q = (constexpr int[]){ 2, 4, 6 };
_Static_assert(((constexpr int[]){ 3, 5, 8 })[2] == 8, "constexpr array");
int main(void)
{
    return q[0] == 2 && q[1] == 4 && q[2] == 6 ? 0 : 1;
}
#elif BUSTER_CASE == 14
struct Box
{
    int v;
};
static const struct Box *const r = &(constexpr struct Box){ .v = 9 };
_Static_assert(((constexpr struct Box){ .v = 7 }).v == 7, "constexpr struct");
int main(void)
{
    return r->v == 9 ? 0 : 1;
}
#elif BUSTER_CASE == 15
int main(void)
{
    const int *p[2];
    _Static_assert(((static constexpr int){ 6 * 7 }) == 42, "static constexpr scalar");
    for (int i = 0; i < 2; i += 1)
    {
        p[i] = &(static constexpr int){ 6 * 7 };
    }
    return p[0] == p[1] && *p[0] == 42 ? 0 : 1;
}
#elif BUSTER_CASE == 16
struct Box
{
    int v;
};
int main(void)
{
    _Static_assert(((static constexpr struct Box){ .v = 7 }).v == 7, "static constexpr struct");
    const int *p = (static constexpr int[3]){ 8, 13, 21 };
    return p[0] == 8 && p[1] == 13 && p[2] == 21 ? 0 : 1;
}
#else
#error "BUSTER_CASE must be 1..16"
#endif
