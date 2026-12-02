static long REGS(long z) { return z + 1000; }
static long ZERO = 5;
static long OLIST = 3;
static long pre_ax = 1, pre_bx = 2, pre_cx = 3, pre_dx = 5;
#define STR(x) #x
#define XSTR(x) STR(x)
#define CAT(a, b) a ## b
#define FIRST(a, ...) a
#define ONE 1
#define pre_e1 101
#define ZERO(n, c, s) + 0
#define REGS(X) \
  X(ax, 1, 2) \
  X(bx, 2, 4) \
  X(cx, 3, 8) \
  X(e1, 4, 1) \
  X(dx, 5, 2)
#define ODD(X) \
  X(  a   +  b , 6, 1) \
  X("q\"x", 7, 1) \
  X(, 8, 1) \
  X(ONE, 9, 1) \
  X(z, 10, 1)
#define RESTS(X) \
  X(ax, 11, 1, 2, 3) \
  X(bx, 12) \
  X(cx, 13, 4) \
  X(dx, 14, 5, 6)
#define OLIST X(ax, 1, 2) X(bx, 2, 4) X(cx, 3, 8) X(e1, 4, 1) X(dx, 5, 2) X(ax, 6, 1) X(bx, 7, 1)
#define X(n, c, s) case (c): return (long)sizeof(XSTR(n)) * 100 + STR(n)[0] + s;
static long reg_info(long v)
{
    switch (v)
    {
        REGS(X)
    }
    return 0;
}
#undef X
long run(long x)
{
    long r = x;
#define X(n, c, s) R_ ## n = (c),
    enum { REGS(X) R_count };
#undef X
    r = r * 7 + R_ax + R_bx * 2 + R_e1 * 3 + R_count;
    r = r * 1000 + reg_info(1) + reg_info(4) * 2 + reg_info(x % 6);
#define X(n, c, s) "<" #n ">",
    static const char* const odd[] = { ODD(X) 0 };
#undef X
    for (int i = 0; odd[i] != 0; i += 1)
    {
        long h = 0;
        for (const char* p = odd[i]; *p != 0; p += 1)
        {
            h = h * 31 + *p;
        }
        r = r * 3 + (h & 0xffff);
    }
#define X(n, c, s) + pre_ ## n
    r = r * 5 + (0 REGS(X));
#undef X
#define X(n, c, ...) + (c)
    r = r * 5 + (0 RESTS(X));
#undef X
#define X(n, c, ...) + FIRST(__VA_ARGS__ + 0, 0)
    r = r * 5 + (0 RESTS(X));
#undef X
#define X(n, c, s) + (c) + REGS(ZERO)
    r = r * 5 + (0 REGS(X));
    r = r * 5 + (0 X(zz, 9, 9));
#undef X
#define X(n, c, s) + (c) * OLIST
    r = r * 5 + (0 OLIST);
    r = r * 5 + (0 OLIST);
#undef X
#define X(n, c, s) + 1000
    r = r * 5 + (0 REGS(X));
#undef X
#define X(n, c, s) + (long)sizeof(#n) * c
    r = r * 5 + (0 ODD(X));
#undef X
    return r;
}
