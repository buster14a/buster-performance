/* A statement expression's if or do under a value the expression around holds in a register (glibc's assert inside an
   expression, a retry loop's value added to a product): the value leaves its register before the branch, on every
   path. Each if's shape runs twice, with the arm's call made and then without it, where a spill made in the arm
   alone would leave the first run's value in the slot. */
static long calls;
static long tries;
static void note(void) { calls += 1; }
static long flaky(long n) { tries += 1; return tries % 3 != 0 ? -1 : n; }
static long two(long a, long b) { return a * 31 + b; }
static long plus7(long a) { return a + 7; }
static long times5(long a) { return a * 5; }
static long (*const table[2])(long) = { plus7, times5 };
#define check(c) ((void)sizeof((c) ? 1 : 0), __extension__ ({ if (c) ; else note(); }))
#define retry(e) ({ __typeof__(e) r_; do { r_ = (e); } while (r_ == -1); r_; })
static long sum(long x) { return (x * 3) + ({ if (x > 100) note(); x + 1; }); }
static void put(long* p, long x) { *p = (check(x < 100), x + 1); }
static void put_at(long* cells, long x) { cells[x & 3] += ({ if (x > 100) note(); else if (x < 0) note(); x + 2; }); }
static double sum_double(double d, long x) { return (d * 1.5) + ({ if (x > 100) note(); d + 0.25; }); }
static long deep(long x)
{
    return (x * 3) + ({ long t = 0; if (x > 100) { t = (x + 1) ^ ((x + 2) + ((x + 3) ^ ((x + 4) + ((x + 5) ^ ((x + 6) + ((x + 7) ^ ((x + 8) + ((x + 9) ^ (x + 10))))))))); } t + x; });
}
static long again(long x) { return (x * 3) + retry(flaky(x)); }
static long argument(long x) { return two(x + 1, ({ if (x > 100) note(); x + 1; })); }
static long callee(long x) { return table[x & 1](({ if (x > 100) note(); x + 1; })); }
static long nested(long x) { return (x * 3) + ({ long u = (x * 5) + ({ if (x > 100) note(); x + 1; }); u; }); }
static long looped(long x) { return (x * 3) + ({ long i = 0, t = 0; do { if (i >= 1) t += plus7(i); i += 1; } while (i < 3); x + t; }); }
long run(long x)
{
    long cells[6] = { 0, 0, 0, 0, 0, 0 };
    unsigned long h = (unsigned long)sum(x + 200);
    h = h * 31 + (unsigned long)sum(x);
    put(&cells[0], x + 200);
    put(&cells[1], x);
    put_at(cells + 2, x + 201);
    put_at(cells + 2, x);
    double d = sum_double((double)x + 200.5, x + 200);
    d = d * 3.0 + sum_double((double)x + 0.5, x);
    h = h * 31 + (unsigned long)deep(x + 200);
    h = h * 31 + (unsigned long)deep(x);
    h = h * 31 + (unsigned long)again(x);
    h = h * 31 + (unsigned long)argument(x + 200);
    h = h * 31 + (unsigned long)argument(x);
    h = h * 31 + (unsigned long)callee(x + 201);
    h = h * 31 + (unsigned long)callee(x);
    h = h * 31 + (unsigned long)nested(x + 200);
    h = h * 31 + (unsigned long)nested(x);
    h = h * 31 + (unsigned long)looped(x);
    for (int i = 0; i < 6; i++)
    {
        h = h * 31 + (unsigned long)cells[i];
    }
    h = h * 31 + (unsigned long)calls;
    h = h * 31 + (unsigned long)tries;
    h = h * 31 + (unsigned long)(long)(d * 8.0);
    return (long)(h >> 1);
}
