/* A function's name in parentheses, written so where a macro of that name takes arguments (musl's getc_unlocked). */
#define twice(x) ((x) * 2)
#define getter(p) (*(p) + 100)
static long (twice)(long x) { return x + x + 1; }
long (getter)(const long* p) { return *p; }
static long ((nested))(long a, long b) { return a * 10 + b; }
static long (*picker(int k))(long) { return k ? twice : 0; }
static long (old_style)() { return 7; }
static long (weights[3]) = { 1, 2, 3 };
static long (*(by_pointer))(long) = twice;
static long ((*by_two))(long) = twice;
long run(long x)
{
    long r = twice(x) * 1000 + (twice)(x);
    r = r * 31 + getter(&x) + (getter)(&x);
    r = r * 31 + nested(x, 3) + picker(1)(x) + old_style();
    r = r * 31 + weights[x % 3] + (long)sizeof(weights) + by_pointer(x) + by_two(x + 1);
    return r;
}
