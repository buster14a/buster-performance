#include <stdio.h>

struct Inner
{
    int a;
    int b;
};

struct Outer
{
    int first;
    union
    {
        struct
        {
            int x;
            int y;
        };
        struct Inner in;
    };
    struct
    {
        int p;
        struct
        {
            int q;
            long r;
        } deep;
    } named;
    struct
    {
        int m;
        union
        {
            int u1;
            long u2;
        };
    };
    int last;
};

struct Many
{
    int m0, m1, m2, m3, m4, m5, m6, m7, m8, m9, m10, m11, m12, m13, m14, m15;
    int m16, m17, m18, m19, m20, m21, m22, m23, m24;
};

static struct Outer table[] =
{
    { .last = 5, .first = 1, .y = 3, .x = 2 },
    { .named.deep.r = 7, .named.p = 4, .in.b = 9, .first = 0, .m = 6, .u2 = 8, .named.deep.q = 2 },
    { .u1 = 11, .m = 10, .last = 12 },
    { .named = { .p = 22, .deep = { .q = 23, .r = 24 } }, .in.a = 25 },
};

static struct Many many[] =
{
    { .m24 = 1, .m0 = 2, .m12 = 3, .m7 = 4, .m20 = 5 },
    { .m3 = 6, .m4 = 7, .m5 = 8, .m6 = 9, .m13 = 10 },
};

int main(void)
{
    int bad = 0;
    long sum = 0;
    if (table[0].first != 1 || table[0].y != 3 || table[0].x != 2 || table[0].last != 5) { bad += 1; }
    if (table[1].named.deep.r != 7 || table[1].named.p != 4 || table[1].in.b != 9 || table[1].first != 0) { bad += 1; }
    if (table[1].m != 6 || table[1].u2 != 8 || table[1].named.deep.q != 2) { bad += 1; }
    if (table[2].u1 != 11 || table[2].m != 10 || table[2].last != 12) { bad += 1; }
    if (table[3].in.a != 25 || table[3].named.p != 22 || table[3].named.deep.q != 23 || table[3].named.deep.r != 24) { bad += 1; }
    if (many[0].m24 != 1 || many[0].m0 != 2 || many[0].m12 != 3 || many[0].m7 != 4 || many[0].m20 != 5 || many[0].m1 != 0) { bad += 1; }
    if (many[1].m3 != 6 || many[1].m4 != 7 || many[1].m5 != 8 || many[1].m6 != 9 || many[1].m13 != 10 || many[1].m24 != 0) { bad += 1; }
    for (int i = 0; i < 4; i += 1)
    {
        sum += table[i].first + table[i].last + table[i].x + table[i].named.p + table[i].named.deep.q + table[i].named.deep.r;
    }
    printf("bad=%d sum=%ld\n", bad, sum);
    return bad != 0;
}
