enum Kind { KIND_NONE, KIND_ONE, KIND_TWO, KIND_SEVEN = 7, KIND_BIG = 200 };
enum Mode { MODE_A = 1, MODE_B = 2, MODE_C = 3 };
struct Inner { unsigned char lo : 4; unsigned char hi : 4; short tail; };
struct Row
{
    unsigned short op : 10;
    unsigned char size : 3;
    signed char delta : 5;
    _Bool flag : 1;
    enum Mode mode : 2;
    unsigned int wide : 20;
    unsigned long long big : 40;
    long long small : 7;
    unsigned char plain;
    short half;
    enum Kind kind;
    _Bool truth;
    unsigned char bytes[2];
    struct Inner inner;
    int last;
};
static const struct Row rows[] = {
    { 1023, 7, 15, 1, MODE_C, 1048575, 1099511627775ull, 63, KIND_BIG, KIND_TWO, KIND_SEVEN, 1, { 1, 2 }, { 15, 1, 300 }, KIND_ONE },
    { KIND_SEVEN, KIND_TWO, KIND_ONE, KIND_NONE, MODE_A, KIND_BIG, 12345, -64, 255, -32768, KIND_NONE, 0, { 3, 4 }, { 1, 2, 3 }, -1 },
    { 5, 6, MODE_A | MODE_B, 1, MODE_B, 7, 8, 9, 10, 11, KIND_ONE, KIND_TWO, 5, 6, 7, 8, 9, 10 },
    { .size = 2, 3, 1, MODE_C, 4, 5, 6, 7, 8, KIND_TWO, },
    { 100, 1, -16, 0 },
    { 2 + 3, 4, 5, 1, MODE_A, 6, 7, 8, 9, 10, KIND_BIG, 2, { 11 }, { .hi = 12 }, 13 },
};
struct Flat { unsigned a : 3; unsigned b : 5; enum Kind c; };
static struct Flat flats[3] = { 1, 2, KIND_ONE, 3, 4, KIND_TWO, 5, 6, KIND_SEVEN };
long run(long x)
{
    static const struct Row local = { 9, 1, 2, 1, MODE_B, 3, 4, 5, 6, 7, KIND_TWO, 1, { 8, 9 }, { 10, 11, 12 }, 13 };
    unsigned long sum = (unsigned long)x;
    for (unsigned i = 0; i < sizeof(rows) / sizeof(rows[0]); i += 1)
    {
        const struct Row* r = &rows[i];
        sum = sum * 31 + r->op + r->size + (unsigned long)(long)r->delta + r->flag + r->mode + r->wide + r->big + (unsigned long)r->small;
        sum = sum * 31 + r->plain + (unsigned long)(long)r->half + r->kind + r->truth + r->bytes[0] + r->bytes[1] + r->inner.lo + r->inner.hi + (unsigned long)(long)r->inner.tail + (unsigned long)(long)r->last;
    }
    for (unsigned i = 0; i < 3; i += 1)
    {
        sum = sum * 31 + flats[i].a + flats[i].b + flats[i].c;
    }
    sum = sum * 31 + local.op + local.wide + local.big + local.kind + local.inner.tail + (unsigned long)(long)local.last;
    return (long)sum;
}
