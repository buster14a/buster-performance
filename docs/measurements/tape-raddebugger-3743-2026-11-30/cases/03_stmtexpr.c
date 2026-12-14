static int calls;
static int flaky(int n) { calls++; return calls < n ? -1 : n * 10; }
#define retry(expr) ({ __typeof__(expr) __ret; do { __ret = (expr); } while (__ret == -1); __ret; })
#define cas(x, k, c) ({ unsigned long _new = (c); __atomic_compare_exchange_n((unsigned long*)(x), &_new, (k), 0, 5, 5); _new; })
long run(long x)
{
    long r = retry(flaky(3)) + calls;
    int y = ({ int t = 0; if (x > 3) t = 1; else t = 2; t; });
    int z = ({ int s = 0, i = 0; do { s += i; i++; } while (i < (int)x % 7 + 2); { int q = s * 2; s = q; } s; });
    int k = ({ int v = (int)x; if (v) { v += 100; } v; }) + ({ int u = 1; do u *= 3; while (u < 50); u; });
    unsigned long cell = 10;
    unsigned long old = cas(&cell, 20, 10), old2 = cas(&cell, 30, 10);
    long w = ({ long a = x, b = 3; a * b; }) + ({ (void)0; 5; });
    ({ if (x == 0) ; else r += 1000; });
    return r * 100000 + y * 10000 + z * 100 + k + (long)(old + old2 + cell) + w;
}
