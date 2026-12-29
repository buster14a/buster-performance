// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
/* C99 flexible-array-member and designated-initializer controls. */
#include <stddef.h>
#include <stdlib.h>

#if BUSTER_CASE == 1
struct IntPacket {
    int count;
    int values[];
};

int main(void)
{
    struct IntPacket *p = malloc(sizeof(struct IntPacket) + 3 * sizeof p->values[0]);
    int ok = p != NULL;
    if (ok) {
        p->count = 3;
        p->values[0] = 10;
        p->values[1] = 20;
        p->values[2] = 30;
        ok = p->count == 3 && p->values[0] == 10 && p->values[1] == 20 && p->values[2] == 30;
        ok = ok && offsetof(struct IntPacket, values) <= sizeof(struct IntPacket) && offsetof(struct IntPacket, values) % sizeof(int) == 0;
        free(p);
    }
    return !ok;
}
#elif BUSTER_CASE == 2
struct DoublePacket {
    char tag;
    double values[];
};

int main(void)
{
    struct DoublePacket *p = malloc(sizeof(struct DoublePacket) + 2 * sizeof p->values[0]);
    int ok = p != NULL;
    if (ok) {
        p->tag = 'x';
        p->values[0] = 1.25;
        p->values[1] = -2.5;
        ok = p->tag == 'x' && p->values[0] == 1.25 && p->values[1] == -2.5;
        ok = ok && offsetof(struct DoublePacket, values) >= sizeof(char) && offsetof(struct DoublePacket, values) <= sizeof(struct DoublePacket) && offsetof(struct DoublePacket, values) % sizeof(double) == 0;
        free(p);
    }
    return !ok;
}
#elif BUSTER_CASE == 3
struct EmptyTail {
    unsigned count;
    unsigned char bytes[];
};

int main(void)
{
    struct EmptyTail *p = malloc(sizeof(struct EmptyTail));
    int ok = p != NULL;
    if (ok) {
        p->count = 7u;
        ok = p->count == 7u && offsetof(struct EmptyTail, bytes) <= sizeof(struct EmptyTail);
        free(p);
    }
    return !ok;
}
#elif BUSTER_CASE == 4
struct Text {
    int length;
    char text[];
};

int main(void)
{
    struct Text *p = malloc(sizeof *p + 5 * sizeof p->text[0]);
    int ok = p != NULL;
    if (ok) {
        p->length = 4;
        for (int i = 0; i < 5; ++i) {
            p->text[i] = "test"[i];
        }
        ok = p->length == 4 && p->text[0] == 't' && p->text[1] == 'e' && p->text[2] == 's' && p->text[3] == 't' && p->text[4] == '\0';
        free(p);
    }
    return !ok;
}
#elif BUSTER_CASE == 5
struct Pair {
    short left;
    short right;
};
struct PairList {
    unsigned count;
    struct Pair pairs[];
};

int main(void)
{
    struct PairList *p = malloc(sizeof *p + 2 * sizeof p->pairs[0]);
    int ok = p != NULL;
    if (ok) {
        p->count = 2;
        p->pairs[0] = (struct Pair){ .left = 1, .right = 2 };
        p->pairs[1] = (struct Pair){ .left = 3, .right = 4 };
        ok = p->count == 2 && p->pairs[0].left == 1 && p->pairs[0].right == 2 && p->pairs[1].left == 3 && p->pairs[1].right == 4;
        free(p);
    }
    return !ok;
}
#elif BUSTER_CASE == 6
struct Tail {
    int header;
    int tail[];
};

int main(void)
{
    struct Tail *dst = malloc(sizeof *dst + 2 * sizeof dst->tail[0]);
    struct Tail src;
    int ok = dst != NULL;
    if (ok) {
        dst->header = 1;
        dst->tail[0] = 10;
        dst->tail[1] = 20;
        src.header = 99;
        *dst = src;
        ok = dst->header == 99 && dst->tail[0] == 10 && dst->tail[1] == 20;
        free(dst);
    }
    return !ok;
}
#elif BUSTER_CASE == 7
struct Triple {
    int a;
    int b;
    int c;
};

int main(void)
{
    struct Triple t = { .b = 5, .a = 2 };
    return !(t.a == 2 && t.b == 5 && t.c == 0);
}
#elif BUSTER_CASE == 8
int main(void)
{
    int a[] = { [3] = 7, [1] = 2 };
    return !(sizeof a / sizeof a[0] == 4 && a[0] == 0 && a[1] == 2 && a[2] == 0 && a[3] == 7);
}
#elif BUSTER_CASE == 9
struct Inner {
    int x;
    int y;
};
struct Outer {
    int a[3];
    struct Inner in;
};

int main(void)
{
    struct Outer o = { .a[2] = 9, .in.y = 4 };
    return !(o.a[0] == 0 && o.a[1] == 0 && o.a[2] == 9 && o.in.x == 0 && o.in.y == 4);
}
#elif BUSTER_CASE == 10
struct Point {
    int x;
    int y;
};

int main(void)
{
    struct Point p[] = { [2].y = 8, [0].x = 3 };
    return !(sizeof p / sizeof p[0] == 3 && p[0].x == 3 && p[0].y == 0 && p[1].x == 0 && p[1].y == 0 && p[2].x == 0 && p[2].y == 8);
}
#elif BUSTER_CASE == 11
int main(void)
{
    int m[][3] = { [1][2] = 5, [0][1] = 4 };
    return !(sizeof m / sizeof m[0] == 2 && m[0][0] == 0 && m[0][1] == 4 && m[0][2] == 0 && m[1][0] == 0 && m[1][1] == 0 && m[1][2] == 5);
}
#elif BUSTER_CASE == 12
int main(void)
{
    int a[4] = { 1, [0] = 5, [2] = 7, 9 };
    return !(a[0] == 5 && a[1] == 0 && a[2] == 7 && a[3] == 9);
}
#elif BUSTER_CASE == 13
union Bytes {
    int whole;
    unsigned char bytes[4];
};

int main(void)
{
    union Bytes u = { .bytes[2] = 9 };
    return !(u.bytes[0] == 0 && u.bytes[1] == 0 && u.bytes[2] == 9 && u.bytes[3] == 0);
}
#elif BUSTER_CASE == 14
int main(void)
{
    int *p = (int[]){ [2] = 9, [0] = 4 };
    return !(p[0] == 4 && p[1] == 0 && p[2] == 9);
}
#elif BUSTER_CASE == 15
int main(void)
{
    char s[] = { [2] = 'c', [0] = 'a' };
    return !(sizeof s == 3 && s[0] == 'a' && s[1] == '\0' && s[2] == 'c');
}
#elif BUSTER_CASE == 16
struct Row {
    int cell;
    int values[2];
};
static const struct Row row = { .values[1] = 7 };

int main(void)
{
    return !(row.cell == 0 && row.values[0] == 0 && row.values[1] == 7);
}
#else
#error "BUSTER_CASE must be in 1..16"
#endif
