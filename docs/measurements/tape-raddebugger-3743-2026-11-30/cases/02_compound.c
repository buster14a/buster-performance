typedef struct { const char* s; unsigned long n; } Str;
typedef struct { int x, y; } P;
typedef struct { P a, b; int t[3]; } Box;
typedef union { struct { unsigned long long min; unsigned long long max; }; unsigned long long v[2]; } Rng;
static unsigned long total(Str s) { return s.n + (unsigned long)s.s[0]; }
static long sum_box(Box b) { return b.a.x + b.a.y * 2 + b.b.x * 3 + b.b.y * 4 + b.t[0] * 5 + b.t[1] * 6 + b.t[2] * 7; }
static long area(const P* p) { return (long)p->x * p->y; }
long run(long x)
{
    Str s = (Str){ "hello", (unsigned long)x };
    long r = (long)total(s) + (long)total((Str){ "abc", 3 }) * 2;
    r += area(&(P){ (int)x, 4 }) * 3;
    Box b = (Box){ { 1, 2 }, .b = { .y = 7, .x = 6 }, { 10, 20, 30 } };
    r += sum_box(b) + sum_box((Box){ 1, 2, 3, 4, 5 }) * 5;
    int* arr = (int[]){ 5, 6, (int)x, 8 };
    r += arr[0] + arr[2] * arr[3] + ((int[4]){ [2] = 9 })[2];
    Rng g = { .min = (unsigned long long)x, .max = (unsigned long long)x + 10 };
    Rng h = (Rng){ .max = 7 };
    r += (long)(g.v[1] - g.v[0]) * 100 + (long)h.v[1] + (long)h.min + (P){ .y = (int)x }.y;
    return r;
}
