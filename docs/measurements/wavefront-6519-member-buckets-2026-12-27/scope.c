// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Resolve the same name at different offsets before, inside and after a scope.
// Force lazy indexing, including a type first seen in a replayed initializer.
struct Frame
{
    int a, b, c, d, e, value;
};

// Evict the first-level cache between declaration and use at each depth.
#define BUSTER_OCTET(p) int p##0, p##1, p##2, p##3, p##4, p##5, p##6, p##7;
#define BUSTER_ROW(p) struct Fill##p { BUSTER_OCTET(a) BUSTER_OCTET(b) BUSTER_OCTET(c) BUSTER_OCTET(d) \
                                       BUSTER_OCTET(e) BUSTER_OCTET(f) BUSTER_OCTET(g) BUSTER_OCTET(h) };
#define BUSTER_FOUR(p) BUSTER_ROW(p##0) BUSTER_ROW(p##1) BUSTER_ROW(p##2) BUSTER_ROW(p##3)
#define BUSTER_ROWS(p) BUSTER_FOUR(p##0) BUSTER_FOUR(p##1) BUSTER_FOUR(p##2) BUSTER_FOUR(p##3)
#define BUSTER_EVICT(p) BUSTER_ROWS(p##0) BUSTER_ROWS(p##1) BUSTER_ROWS(p##2) BUSTER_ROWS(p##3) \
                        BUSTER_ROWS(p##4) BUSTER_ROWS(p##5) BUSTER_ROWS(p##6) BUSTER_ROWS(p##7)
BUSTER_EVICT(file)

#ifdef BUSTER_SIZED
#define BUSTER_SIZE 2
#else
#define BUSTER_SIZE
#endif

static void* roots[BUSTER_SIZE] = {
    &(struct Origin { int a, b, c, d, value, e; }){ .value = 31, .e = 37 },
    &(struct Origin){ .value = 41, .b = 43 },
};

int main(void)
{
    BUSTER_EVICT(start)
    struct Frame outer = { .value = 11, .c = 17 };
    int result = outer.value;
    {
        struct Frame
        {
            long value, e, d, c, b, a;
        };
        BUSTER_EVICT(inner)
        struct Frame local = { .value = 19, .a = 23 };
        result += local.value + local.a;
    }
    if (0)
    {
        struct Frame
        {
            long e, d, c, value, b, a;
        } dead = { .value = 29 };
        result += dead.value;
    }
    BUSTER_EVICT(after)
    struct Frame again = { .value = 47 };
#ifdef BUSTER_MISSING
    return again.missing;
#else
    result += again.value + outer.c;
    result += ((struct Origin*)roots[0])->value + ((struct Origin*)roots[1])->b;
    return result != 191;
#endif
}
