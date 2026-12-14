# cases.py: the test-tape run cases. Each defines `long run(long x)`; clang -O0 -fwrapv gives the frozen results.
# Writes cases.inc (the C table) and, with --check GEN, runs nothing else.
import subprocess, os, sys, tempfile

CASES = []
def case(name, arg, src):
    CASES.append((name, arg, src.strip('\n')))

case('precedence', 17, r'''
long run(long x)
{
    return x * 3 + 7 / 2 - (x % 5) * -2 + (x << 2 | 1) - (x >> 1 & 3) + (x ^ 0x55);
}
''')
case('unsigned wrap and shifts', 123456789, r'''
long run(long x)
{
    unsigned int u = (unsigned int)x * 2654435761u;
    unsigned long w = (unsigned long)x * 0x9e3779b97f4a7c15ul;
    return (long)(u >> 7) ^ (long)(u << 3) ^ (long)(w >> 33) ^ (long)(w << 5);
}
''')
case('narrow conversions', 1000003, r'''
long run(long x)
{
    signed char c = (signed char)(x * 37);
    unsigned char uc = (unsigned char)(x * 41);
    short s = (short)(x * 12345);
    unsigned short us = (unsigned short)(x * 54321);
    int i = (int)(x * 1000003);
    unsigned int ui = (unsigned int)(x * 3000000019u);
    return c + uc * 3 + s * 5 + us * 7 + (long)i * 11 + (long)ui * 13;
}
''')
case('comparisons and logic', 42, r'''
static int calls;
static int bump(int v)
{
    calls += 1;
    return v;
}
long run(long x)
{
    long r = 0;
    r += (x > 41) + (x >= 42) * 2 + (x < 43) * 4 + (x <= 41) * 8 + (x == 42) * 16 + (x != 42) * 32;
    r += (bump(0) && bump(1)) * 64;
    r += (bump(1) || bump(1)) * 128;
    r += (bump(1) && bump(0)) * 256;
    r += (!x) * 512 + (!!x) * 1024;
    unsigned int u = (unsigned int)-1;
    r += (u > 0) * 2048 + ((int)u < 0) * 4096 + (-1 < 0u) * 8192;
    return r * 100 + calls;
}
''')
case('conditional operator', 9, r'''
long run(long x)
{
    long a = x > 5 ? x < 8 ? 1 : x == 9 ? 2 : 3 : 4;
    long b = x & 1 ? x * 2 : x / 2;
    long c = (x > 100 ? a : b) + (x ? 10 : 20);
    return a * 10000 + b * 100 + c;
}
''')
case('while loop', 27, r'''
long run(long x)
{
    long steps = 0;
    while (x != 1)
    {
        x = x & 1 ? 3 * x + 1 : x / 2;
        steps += 1;
    }
    return steps;
}
''')
case('for loops with break and continue', 50, r'''
long run(long x)
{
    long sum = 0;
    for (long i = 0; i < x; i += 1)
    {
        if (i % 3 == 0)
        {
            continue;
        }
        for (long j = i; j > 0; j -= 1)
        {
            if (j * j > 5 * i)
            {
                continue;
            }
            if (j == 2)
            {
                break;
            }
            sum += i * j;
        }
        if (sum > 100000)
        {
            break;
        }
    }
    return sum;
}
''')
case('do while', 12345, r'''
long run(long x)
{
    long digits = 0;
    long reversed = 0;
    do
    {
        reversed = reversed * 10 + x % 10;
        x /= 10;
        digits += 1;
    } while (x != 0);
    return reversed * 10 + digits;
}
''')
case('sparse switch', 7, r'''
static long pick(long v)
{
    long r = 0;
    switch (v)
    {
        case -5: r += 1;
        case 0: r += 10; break;
        case 1000: r += 100; break;
        case 70000: r += 1000;
        case 7: r += 10000;
        default: r += 100000; break;
        case 123456789: r = 7; break;
    }
    return r;
}
long run(long x)
{
    return pick(x) + pick(-5) * 3 + pick(1000) * 5 + pick(70000) * 7 + pick(123456789) * 11 + pick(4) * 13;
}
''')
case('dense switch', 6, r'''
static long pick(long v)
{
    long r;
    switch (v)
    {
        case 0: r = 3; break;
        case 1: r = 1; break;
        case 2: r = 4; break;
        case 3: r = 1; break;
        case 4: r = 5; break;
        case 5: r = 9; break;
        case 6: r = 2; break;
        case 7: r = 6; break;
        case 8: r = 5; break;
        case 9: r = 3; break;
        default: r = -1; break;
    }
    return r;
}
long run(long x)
{
    long r = 0;
    for (long i = -2; i < 13; i += 1)
    {
        r = r * 7 + pick(i) + pick(x);
    }
    return r;
}
''')
case('goto', 10, r'''
long run(long x)
{
    long r = 0;
    long i = 0;
again:
    if (i >= x)
    {
        goto done;
    }
    r += i * i;
    i += 1;
    if (i == 7)
    {
        goto skip;
    }
    r += 1;
skip:
    goto again;
done:
    return r;
}
''')
case('arrays and pointers', 5, r'''
long run(long x)
{
    int a[16];
    int* p = a;
    for (int i = 0; i < 16; i += 1)
    {
        *p++ = i * (int)x + 1;
    }
    int* q = &a[3];
    long r = q[2] + *(q - 1) * 3 + (p - q) * 100 + (q < p) * 1000;
    q += 4;
    r += *q * 7 + q[-2];
    char* bytes = (char*)a;
    r += bytes[4] + (long)sizeof(a) * 10000;
    return r;
}
''')
case('two dimensions', 3, r'''
long run(long x)
{
    long m[4][5];
    for (long i = 0; i < 4; i += 1)
    {
        for (long j = 0; j < 5; j += 1)
        {
            m[i][j] = i * 10 + j + x;
        }
    }
    long (*row)[5] = m + 1;
    long r = 0;
    for (long j = 0; j < 5; j += 1)
    {
        r += row[1][j] * (j + 1) + (*row)[j];
    }
    return r + (long)sizeof(m) + (long)sizeof(*row) * 1000;
}
''')
case('structs', 11, r'''
typedef struct Point
{
    int x;
    int y;
} Point;
typedef struct Box
{
    Point low;
    Point high;
    char tag;
    long weight;
} Box;
long run(long x)
{
    Box a = { { 1, 2 }, { (int)x, (int)x * 2 }, 'k', 99 };
    Box b = a;
    b.low.x += 5;
    b.high = a.low;
    Box* p = &b;
    p->weight -= x;
    p->tag += 1;
    Point* q = &p->high;
    q->y *= 9;
    return a.low.x + a.high.y * 10 + b.low.x * 100 + b.high.y * 1000 + b.weight * 10000 + b.tag * 100000 + (long)sizeof(Box) * 10000000;
}
''')
case('linked list', 6, r'''
struct Node
{
    long value;
    struct Node* next;
};
long run(long x)
{
    struct Node nodes[8];
    struct Node* head = 0;
    for (long i = 0; i < 8; i += 1)
    {
        nodes[i].value = i * x + 1;
        nodes[i].next = head;
        head = &nodes[i];
    }
    long r = 0;
    for (struct Node* n = head; n; n = n->next)
    {
        r = r * 3 + n->value;
    }
    return r;
}
''')
case('union', 0x12345678, r'''
union Word
{
    unsigned int whole;
    unsigned short halves[2];
    unsigned char bytes[4];
};
long run(long x)
{
    union Word w;
    w.whole = (unsigned int)x;
    long r = w.bytes[0] + w.bytes[3] * 256 + w.halves[1] * 65536l;
    w.bytes[1] = 0xff;
    return r ^ w.whole;
}
''')
case('bit fields', 77, r'''
struct Flags
{
    unsigned int a : 3;
    int b : 5;
    unsigned int c : 12;
    unsigned int d : 20;
    int e : 1;
};
long run(long x)
{
    struct Flags f = { 0 };
    f.a = (unsigned int)x;
    f.b = (int)x;
    f.c = (unsigned int)(x * 100);
    f.d = (unsigned int)x << 9;
    f.e = 1;
    f.c += 5;
    f.b -= 3;
    return f.a + f.b * 10 + f.c * 1000 + (long)(f.d >> 6) * 10000000 + f.e + (long)sizeof(struct Flags) * 100;
}
''')
case('enums and sizeof', 2, r'''
enum Color
{
    RED,
    GREEN = 5,
    BLUE,
    WIDE = 1 << 20
};
long run(long x)
{
    enum Color c = (enum Color)(x + 4);
    long r = RED + GREEN * 10 + BLUE * 100 + (c == BLUE) * 1000 + WIDE;
    r += (long)sizeof(char) + (long)sizeof(short) * 10 + (long)sizeof(int) * 100 + (long)sizeof(long) * 1000 + (long)sizeof(void*) * 10000;
    r += (long)sizeof(enum Color) * 100000 + (long)_Alignof(long) * 1000000 + (long)sizeof r * 10000000;
    return r;
}
''')
case('many arguments', 3, r'''
static long mix(long a, int b, short c, char d, unsigned e, long f, long g, int h, long i, unsigned char j)
{
    return a + b * 2 + c * 3 + d * 5 + (long)e * 7 + f * 11 + g * 13 + h * 17 + i * 19 + j * 23;
}
long run(long x)
{
    return mix(x, (int)x + 1, (short)(x + 2), (char)(x + 3), (unsigned)(x + 4), x + 5, x + 6, (int)x + 7, x + 8, (unsigned char)(x + 9)) + mix(1, 2, 3, 4, 5, 6, 7, 8, 9, 10) * 1000;
}
''')
case('recursion', 20, r'''
static long fib(long n)
{
    return n < 2 ? n : fib(n - 1) + fib(n - 2);
}
static long gcd(long a, long b)
{
    return b == 0 ? a : gcd(b, a % b);
}
long run(long x)
{
    return fib(x) * 100 + gcd(x * 21, 1071);
}
''')
case('function pointers', 4, r'''
static long twice(long v)
{
    return v * 2;
}
static long square(long v)
{
    return v * v;
}
static long apply(long (*f)(long), long v, int times)
{
    while (times-- > 0)
    {
        v = f(v);
    }
    return v;
}
long run(long x)
{
    long (*table[2])(long) = { twice, square };
    long (*f)(long) = x > 3 ? square : twice;
    return apply(table[0], x, 5) + apply(table[1], x, 2) * 1000 + f(x) + (*table[1])(3) * 1000000;
}
''')
case('records by value', 8, r'''
typedef struct Pair
{
    long a;
    long b;
} Pair;
typedef struct Big
{
    long v[5];
    int tail;
} Big;
typedef struct Small
{
    char c;
    short s;
} Small;
static Pair swap(Pair p)
{
    Pair r = { p.b, p.a };
    return r;
}
static Big fill(long seed, Small s)
{
    Big b;
    for (int i = 0; i < 5; i += 1)
    {
        b.v[i] = seed * (i + 1) + s.c;
    }
    b.tail = s.s;
    return b;
}
static long total(Big b, Pair p, Small s)
{
    long r = b.tail + p.a * 3 + p.b * 5 + s.c + s.s;
    for (int i = 0; i < 5; i += 1)
    {
        r += b.v[i];
    }
    return r;
}
long run(long x)
{
    Pair p = { x, x + 100 };
    Small s = { 3, 400 };
    Pair q = swap(p);
    Big b = fill(x, s);
    return total(b, swap(q), s) + q.a * 100000 + total(fill(2, s), q, s) * 1000000;
}
''')
case('globals', 13, r'''
static int counter = 5;
long shared = 1000;
static long table[6] = { 1, 1, 2, 3, 5, 8 };
static long* cursor = &table[2];
static const char letters[] = "tape";
struct Named
{
    const char* name;
    long* where;
    int values[3];
};
static struct Named named = { "path", &shared, { 7, 8 } };
static long zeroes[100];
long run(long x)
{
    counter += (int)x;
    shared -= counter;
    cursor += 2;
    zeroes[x] = table[5] + *cursor;
    long r = counter + shared * 10 + *cursor * 10000 + zeroes[x] * 100000 + zeroes[0] + letters[1] + (long)sizeof(letters) * 1000000;
    r += named.name[2] + *named.where + named.values[1] * 3 + named.values[2];
    return r;
}
''')
case('strings', 3, r'''
static long length(const char* s)
{
    long n = 0;
    while (s[n])
    {
        n += 1;
    }
    return n;
}
long run(long x)
{
    const char* a = "one core" " and its lanes";
    char b[] = "window\n\t\x41\101\0tail";
    const char* list[] = { "a", "bc", "def" };
    long r = length(a) + length(b) * 100 + (long)sizeof(b) * 10000 + length(list[x - 1]) * 1000000;
    r += a[4] + b[6] + b[8] + b[9] + "xyz"[1] + 'q' + '\'' + '\\';
    return r;
}
''')
case('static locals', 5, r'''
static long next(void)
{
    static long state = 7;
    state = state * 31 + 3;
    return state;
}
long run(long x)
{
    long r = 0;
    for (long i = 0; i < x; i += 1)
    {
        r ^= next();
    }
    return r;
}
''')
case('compound assignment', 1000, r'''
long run(long x)
{
    long a = x;
    a += 7; a -= 3; a *= 5; a /= 3; a %= 1000; a <<= 4; a >>= 1; a |= 0x101; a &= 0xffff; a ^= 0x0f0f;
    unsigned char c = 200;
    c += 100;
    c <<= 1;
    short s = 30000;
    s += 10000;
    int i = 7;
    i *= -3;
    i /= 2;
    unsigned u = 5;
    u -= 10;
    u >>= 28;
    long* p = &a;
    *p += c + s + i + u;
    return a;
}
''')
case('increments', 4, r'''
long run(long x)
{
    long a[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    long* p = a;
    long i = x;
    long r = i++ + ++i;
    r = r * 10 + i-- - --i;
    r = r * 10 + *p++ + *++p;
    r = r * 10 + (*p)++ + ++*p;
    r = r * 10 + p[1]-- + --p[1];
    r = r * 10 + a[i++] + a[--i];
    char c = 127;
    c++;
    r = r * 1000 + c;
    return r + i;
}
''')
case('comma and casts', 9, r'''
long run(long x)
{
    long a = (x += 1, x * 2);
    long b = 0;
    for (long i = 0, j = 10; i < j; i += 1, j -= 1)
    {
        b += i * j;
    }
    void* p = &a;
    long* q = (long*)p;
    unsigned long bits = (unsigned long)q;
    long same = (long*)bits == &a;
    return a + b * 100 + same * 100000 + (long)(char)300 + (long)(unsigned char)-1 + (long)(short)70000 + (long)(_Bool)x * 7;
}
''')
case('wide arithmetic', 987654321, r'''
long run(long x)
{
    long long a = (long long)x * x;
    unsigned long long b = (unsigned long long)x * 0xfedcba9876543211ull;
    long r = (long)(a / 12345) + (long)(a % 12345) + (long)(b / 1000003) + (long)(b % 1000003);
    r += (-a) / 77 + (-a) % 77 + (long)((unsigned long long)-a / 77);
    r += (long)(b >> 60) + (long)(a >> 20) + (long)((-a) >> 20);
    int small = (int)x;
    unsigned usmall = (unsigned)x;
    r += small / 7 + small % 7 + (-small) / 7 + (-small) % 7 + (long)(usmall / 7u) + (long)(usmall % 7u);
    return r;
}
''')
case('floating point', 7, r'''
static double half(double v)
{
    return v / 2;
}
long run(long x)
{
    double d = x * 1.5 + 0.25;
    float f = (float)x / 3;
    d += half(d) + f;
    float g = f * f - 1.0f;
    long r = (long)d + (long)(g * 1000) + (long)(d * 1e6);
    r += (d > 10.0) + (f < 2.5f) * 2 + (d == d) * 4 + (g != f) * 8;
    unsigned u = (unsigned)(d * 3);
    int i = (int)-d;
    double back = u + i + (double)x;
    return r + (long)back * 1000 + (long)(float)1e10 + (long)(0.1 + 0.2 > 0.3);
}
''')
case('initializers', 2, r'''
struct Item
{
    int id;
    char name[6];
    long values[3];
};
long run(long x)
{
    int plain[5] = { 1, 2, 3 };
    int designated[6] = { [1] = 10, [4] = 40, 50 };
    struct Item items[3] = { { 1, "one", { 1, 2, 3 } }, { .name = "two", .id = 2 }, { 3, { 't', 'h' }, { [2] = 9 } } };
    char text[8] = "abc";
    long r = plain[2] + plain[4] + designated[1] + designated[4] + designated[5] + designated[0];
    r = r * 10 + items[1].id + items[1].name[2] + items[2].values[2] + items[0].values[x] + items[2].name[1] + items[2].name[3];
    r = r * 10 + text[2] + text[5] + (long)sizeof(items);
    int size_from[] = { 1, 2, 3, 4, 5, 6, 7 };
    return r * 100 + (long)(sizeof(size_from) / sizeof(size_from[0]));
}
''')
case('macros', 6, r'''
#define SIX 6
#define TWICE(v) ((v) + (v))
#define APPLY(f, v) f(v)
#define JOIN(a, b) a##b
#define TEXT(v) #v
#define TEXT_OF(v) TEXT(v)
#define SUM(first, ...) sum(first, __VA_ARGS__, 0)
#define EMPTY
#define NESTED TWICE(SIX) + JOIN(SI, X)
static long self = 3;
#define self (self + 1)
static long sum(long first, long a, long b, long c)
{
    return first + a * 10 + b * 100 + c * 1000;
}
long run(long x)
{
    long JOIN(va, lue) = TWICE(x) EMPTY;
    long r = APPLY(TWICE, value) + NESTED + SUM(1, 2, 3) + self;
    r += (long)sizeof(TEXT(a  b   c)) * 10000 + (long)sizeof(TEXT_OF(SIX)) * 100000 + TEXT_OF(TWICE(1))[3];
#undef SIX
#define SIX 60
    return r + SIX * 1000000;
}
''')
case('conditional compilation', 1, r'''
#define LEVEL 3
#if LEVEL > 5
#error not this
#elif LEVEL == 3 && defined(LEVEL) && !defined(MISSING)
#define PICK 30
#else
#define PICK 1
#endif
#ifdef MISSING
#define SECOND 1
#else
#ifndef SECOND
#define SECOND 200
#endif
#endif
#if 0
this text is skipped: it isn't C, "a literal with /* inside", '"', # not a directive
#elif (1 << 4) == 16 && 'a' == 97 && (-1 < 0) && (2 > 1 ? 1 : 0)
#define THIRD 5000
#endif
long run(long x)
{
    return x + PICK + SECOND + THIRD /* a comment */ + 7 // a line comment
        ;
}
''')
case('types and qualifiers', 12, r'''
typedef unsigned long Size;
typedef const char* Text;
typedef struct Wrapped
{
    Size count;
    volatile int live;
} Wrapped;
typedef long Row[4];
typedef long (*Step)(long);
static long plus(long v)
{
    return v + 1;
}
long run(long x)
{
    const Size limit = 40;
    Wrapped w = { (Size)x, 1 };
    Row row = { 1, 2, 3, 4 };
    Step step = plus;
    Text text = "qualifiers";
    register int counted = 0;
    for (Size i = 0; i < limit && w.live; i += w.count)
    {
        counted += 1;
    }
    signed long int a = -3;
    unsigned long int b = 3;
    long unsigned c = (Size)a + b;
    return counted + row[3] * 10 + step(x) * 100 + text[1] * 1000 + (long)c + (long)sizeof(Row) * 100000;
}
''')
case('booleans', 256, r'''
long run(long x)
{
    _Bool a = x;
    _Bool b = x & 0xff;
    _Bool c = 0.5;
    _Bool d = &x;
    a += 5;
    return a + b * 10 + c * 100 + d * 1000 + (long)sizeof(_Bool) * 10000 + (_Bool)(x >> 8) * 100000;
}
''')
case('variable arguments', 4, r'''
typedef __builtin_va_list va_list;
static long gather(int count, ...)
{
    va_list ap;
    __builtin_va_start(ap, count);
    long r = 0;
    for (int i = 0; i < count; i += 1)
    {
        if (i % 3 == 2)
        {
            r += (long)(__builtin_va_arg(ap, double) * 10);
        }
        else if (i % 3 == 1)
        {
            r += __builtin_va_arg(ap, int) * 3;
        }
        else
        {
            r += __builtin_va_arg(ap, long);
        }
    }
    __builtin_va_end(ap);
    return r;
}
long run(long x)
{
    return gather(9, x, 2, 1.5, 100l, 4, 2.5, 1000l, 6, 3.5) + gather(0) + gather(1, 7l) * 100000;
}
''')
case('pointer comparisons', 5, r'''
long run(long x)
{
    long a[10];
    long* low = &a[1];
    long* high = &a[x + 2];
    long r = (high - low) + (low < high) * 10 + (high <= low) * 100 + (low != high) * 1000 + (&a[10] - a) * 10000;
    char* bytes = (char*)high;
    r += (bytes - (char*)low) * 100000;
    long* null = 0;
    r += (null == 0) * 10000000 + (low && !null) * 20000000;
    return r;
}
''')
case('negative operands', -37, r'''
long run(long x)
{
    long r = x / 5 + x % 5 * 10 + (x >> 2) * 100 + (-x) / 5 * 1000 + (x / -5) * 10000;
    int i = (int)x;
    r += (i >> 1) + (i / 4) * 3 + (i % 8) * 5 + ((unsigned)i >> 28) * 7 + (i < 0 ? -i : i) * 11;
    r += ~x + -(-x) + +x + (x & -x) * 13;
    return r;
}
''')
case('a large frame', 100, r'''
long run(long x)
{
    int big[5000];
    long wide[600];
    for (int i = 0; i < 5000; i += 1)
    {
        big[i] = i * (int)x;
    }
    for (int i = 0; i < 600; i += 1)
    {
        wide[i] = big[i * 8] + i;
    }
    char small = 3;
    return wide[599] + big[4999] + small + wide[0];
}
''')
case('scopes', 3, r'''
static long x_global = 50;
long run(long x)
{
    long v = x;
    {
        long v = x * 2;
        {
            long v = x * 3;
            x_global += v;
        }
        x_global += v;
    }
    for (int v = 0; v < 2; v += 1)
    {
        long x_global = 1000;
        x_global += v;
        v += (int)x_global / 1000;
    }
    do { long v = 7; x_global += v; } while (0);
    return x_global + v;
}
''')
case('nested calls', 2, r'''
static long add3(long a, long b, long c)
{
    return a + b * 10 + c * 100;
}
static long id(long v)
{
    return v;
}
long run(long x)
{
    return add3(id(x), add3(id(1), id(2), add3(x, x, x)), id(add3(id(id(3)), x ? id(4) : id(5), id(6) + id(7)))) + add3(x++, x++, x++);
}
''')
case('character and integer constants', 0, r'''
long run(long x)
{
    long r = 'a' + '\n' + '\0' + '\x7f' + '\177' + L'c' + 0x7fffffff + 017 + 0b101 + 1u + 2l + 3ul + 4ll + 5ull;
    r += (long)sizeof(1) + (long)sizeof(1l) * 10 + (long)sizeof(4294967296) * 100 + (long)sizeof(2147483648) * 1000 + (long)sizeof(0x80000000) * 10000;
    r += (long)sizeof('a') * 100000 + (long)sizeof(1.0) * 1000000 + (long)sizeof(1.0f) * 10000000;
    r += (-2147483647 - 1 < 0) + (0x80000000 > 0) * 2 + (18446744073709551615ull == -1ul) * 4;
    return r + x;
}
''')

case('a kept expansion and a later definition', 3, r'''
#define PASTE(a) a ## x
#define THROUGH(a) PASTE(a)
#define KEPT THROUGH(N)
#define LEVEL 1
#define SAVE _Pragma("push_macro(\"LEVEL\")")
long run(long x)
{
    long Nx = 5;
    long qx = 7;
    long r = KEPT + KEPT;
#define N q
    r = r * 100 + KEPT;
    SAVE
#undef LEVEL
#define LEVEL 2
    SAVE
#undef LEVEL
#define LEVEL 3
    r = r * 10 + LEVEL;
#pragma pop_macro("LEVEL")
    r = r * 10 + LEVEL;
#pragma pop_macro("LEVEL")
    r = r * 10 + LEVEL;
    return r + x;
}
''')

case('plans for nested macros', 5, r'''
static long INNER(long v)
{
    return v + 1000;
}
#define CAT(a, b) a ## b
#define XCAT(a, b) CAT(a, b)
#define TWO(p, q, r) XCAT(XCAT(p, q), r)
#define PREC(name, r) CAT(name, r)
#define DECL_1(type, function, suffix, args) static type PREC(function, suffix) args
#define DECL(type, function, suffix, args) DECL_1(type, function, suffix, args); DECL_1(type, CAT(__, function), suffix, args)
#define CALL(function, suffix, args) DECL(REAL, function, suffix, args)
#define REAL long
CALL(up,, (REAL v));
CALL(up, f, (REAL v));
#undef REAL
#define REAL int
CALL(down, l, (REAL v, REAL w));
static long up(long v) { return v + 1; }
static long __up(long v) { return v + 2; }
static long upf(long v) { return v + 3; }
static long __upf(long v) { return v + 4; }
static int downl(int v, int w) { return v - w; }
static int __downl(int v, int w) { return v - 2 * w; }
#define G(p) INNER(p)
#define INNER(p) CAT(OB, p)
#define OB1 INNER(1) * 3
#define OB2 7
#define ab 7 + v
#define PAIR 4, 5
#define mn 2, 3
#define VAR(x, ...) ((x) * 10 + (__VA_ARGS__ + 0))
#define ONE(p) VAR(p)
#define ID2(q) VAR(q)
#define CATV2(p) ID2(m ## p)
#define EMPTY
#define H2(a) a ## x
#define G2(a) H2(a)
#define FN(p) (G2(EMPTY N) + G2(M) + G2(p))
#define PICK(a, b, c, ...) c
#define V(...) PICK(__VA_ARGS__, two, one, zero)
#define ID(x) ((x) + 5)
#define APPLY(f, args) f args
#define LATER(args) ID args
#define DIRECT(p, q) #p q
#define WRAP1(p) (p)
#define WRAP2(p, q) (WRAP1(p) * 100 + WRAP1(q))
enum { zero, one, two };
long run(long x)
{
    long vc = 100;
    long Nx = 1, qx = 2, Mx = 10, rx = 20, kx = 100, sx = 200;
    unsigned long r = (unsigned long)(up(x) + __up(x) * 10 + upf(x) * 100 + __upf(x) * 1000 + downl(9, 2) * 10000 + __downl(9, 2) * 100000);
    r = r * 31 + TWO(a, b, c) + TWO(v, , c) + TWO(v, c + v, c) + G(1) + G(2) + G(1);
    r = r * 31 + ONE(PAIR) + ONE(PAIR) + CATV2(n) + CATV2(n);
    r = r * 31 + FN(k);
#define N q
    r = r * 31 + FN(k);
#define M r
    r = r * 31 + FN(k);
#define k s
    r = r * 31 + FN(k);
    r = r * 31 + V(a) * 10 + V(a, b);
    r = r * 31 + APPLY(ID, (1)) + APPLY(ID, (1)) + LATER((2)) + LATER((2));
    r = r * 31 + (long)sizeof(DIRECT(x  y, )) + (long)sizeof(DIRECT(x  y, ));
    r = r * 31 + WRAP2(__COUNTER__, __COUNTER__) + WRAP2(__COUNTER__, __COUNTER__) + WRAP1(__COUNTER__);
    return (long)(r % 1000000007ul);
}
''')

def clang_result(src, arg, workdir):
    path = os.path.join(workdir, 'c.c')
    main = src + '\n#include <stdio.h>\nint main(void) { printf("%ld\\n", run(' + str(arg) + 'l)); return 0; }\n'
    open(path, 'w').write(main)
    exe = os.path.join(workdir, 'c.exe')
    out = subprocess.run(['clang', '-O0', '-fwrapv', '-w', '-std=gnu17', path, '-o', exe], capture_output=True, text=True)
    if out.returncode != 0:
        raise SystemExit('clang refuses a case:\n' + out.stderr[:2000])
    results = []
    for opt in ('-O0', '-O2'):
        subprocess.run(['clang', opt, '-fwrapv', '-w', '-std=gnu17', path, '-o', exe], check=True)
        results.append(subprocess.run([exe], capture_output=True, text=True).stdout.strip())
    if results[0] != results[1]:
        raise SystemExit('a case depends on the optimization level: ' + src[:200])
    ub = subprocess.run(['clang', '-O0', '-fwrapv', '-w', '-std=gnu17', '-fsanitize=undefined', '-fno-sanitize-recover=undefined', path, '-o', exe], capture_output=True, text=True)
    run = subprocess.run([exe], capture_output=True, text=True)
    if run.returncode != 0 or run.stdout.strip() != results[0]:
        raise SystemExit('a case has undefined behaviour:\n' + run.stderr[:2000] + src[:300])
    return int(results[0])

def c_string(src):
    lines = []
    for line in src.split('\n'):
        escaped = line.replace('\\', '\\\\').replace('"', '\\"')
        lines.append('          "' + escaped + '\\n"')
    return '\n'.join(lines)

with tempfile.TemporaryDirectory() as work:
    out = []
    for name, arg, src in CASES:
        expected = clang_result(src, arg, work)
        out.append('    {\n        .name = "%s",\n        .argument = %d,\n        .expected = INT64_C(%d),\n        .source =\n%s,\n    },' % (name, arg, expected, c_string(src)))
        print(name, arg, expected, file=sys.stderr)
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'cases.inc'), 'w').write('\n'.join(out) + '\n')
print(len(CASES), 'cases', file=sys.stderr)
