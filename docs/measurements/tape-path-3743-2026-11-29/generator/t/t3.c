// t3.c: the generator's own test of deep expressions, calls inside arguments, records of every class by value,
// arguments past the registers, variadic overflow areas, narrow arithmetic and member chains; compared with clang's.
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

typedef struct { float a; float b; } TwoFloats;          // one vector register
typedef struct { float a; int b; } FloatInt;             // one general register
typedef struct { double a; int b; } DoubleInt;           // a vector and a general register
typedef struct { int a; double b; } IntDouble;           // a general and a vector register
typedef struct { char bytes[3]; } Three;
typedef struct { char bytes[13]; } Thirteen;
typedef struct { char bytes[17]; } Seventeen;            // in memory
typedef struct { long a; long b; } TwoLongs;             // rax and rdx
typedef struct { double a; double b; } TwoDoubles;       // xmm0 and xmm1
typedef struct Node Node;
struct Node { Node* next; int value; struct { short lo; short hi; } range; int (*apply)(Node*, int); long weights[4]; };

static int apply_add(Node* n, int v) { return n->value + v; }
static int apply_mul(Node* n, int v) { return n->value * v; }

static TwoFloats two_floats(float a, float b) { TwoFloats r = { a, b }; return r; }
static FloatInt float_int(float a, int b) { FloatInt r = { a, b }; return r; }
static DoubleInt double_int(double a, int b) { DoubleInt r = { a, b }; return r; }
static IntDouble int_double(int a, double b) { IntDouble r = { a, b }; return r; }
static Three three(char a) { Three r = { { a, (char)(a + 1), (char)(a + 2) } }; return r; }
static Thirteen thirteen(char a) { Thirteen r; for (int i = 0; i < 13; i++) r.bytes[i] = (char)(a + i); return r; }
static Seventeen seventeen(char a) { Seventeen r; for (int i = 0; i < 17; i++) r.bytes[i] = (char)(a + i); return r; }
static TwoLongs two_longs(long a, long b) { TwoLongs r = { a, b }; return r; }
static TwoDoubles two_doubles(double a, double b) { TwoDoubles r = { a, b }; return r; }

static double take_all(TwoFloats a, FloatInt b, DoubleInt c, IntDouble d, Three e, Thirteen f, Seventeen g, TwoLongs h, TwoDoubles i)
{
    return a.a + a.b + b.a + b.b + c.a + c.b + d.a + d.b + e.bytes[2] + f.bytes[12] + g.bytes[16] + h.a + h.b + i.a + i.b;
}

static double many_doubles(double a, double b, double c, double d, double e, double f, double g, double h, double i, double j, int k, float l)
{
    return a + 2 * b + 3 * c + 4 * d + 5 * e + 6 * f + 7 * g + 8 * h + 9 * i + 10 * j + 11 * k + 12 * l;
}

static double overflow_va(int count, ...)
{
    va_list ap;
    va_start(ap, count);
    double total = 0;
    for (int i = 0; i < count; i++)
    {
        total += va_arg(ap, long) * (i + 1);
        total += va_arg(ap, double) * (i + 1);
    }
    va_list copy;
    va_copy(copy, ap);
    total += va_arg(copy, int);
    va_end(copy);
    va_end(ap);
    return total;
}

static int depth(int a, int b, int c, int d, int e, int f)
{
    return ((a + b) * (c + d) - (e + f) * (a - b)) * (((c - d) * (e - f) + (a * c)) - ((b * d) + (e * f) * ((a + c) * (b + d) - (e - a) * (f - b))))
         + ((a ^ b) | (c & d)) * ((e << 2) - (f >> 1)) - (((a + 1) * (b + 2) * (c + 3)) - ((d + 4) * (e + 5) * (f + 6))) * ((a | f) + (b & e) * ((c ^ d) - (a + (b * (c + (d * (e + f)))))));
}

static int id(int v) { return v; }
static int add3(int a, int b, int c) { return a + b * 10 + c * 100; }
static long mix(long a, int b, long c, int d) { return a - b + c * d; }

static void calls(void)
{
    int a = 3;
    int r = add3(id(1) + id(2), add3(id(a), id(a + 1), id(a + 2)), add3(add3(1, 2, 3), id(4), a++ + id(a)));
    printf("nested calls %d %d\n", r, a);
    long m = mix(mix(1, 2, 3, 4), (int)mix(5, 6, 7, 8), mix(9, id(10), 11, id(12)), (int)(mix(13, 14, 15, 16) % 7));
    printf("mix %ld\n", m);
    printf("depth %d %d\n", depth(1, 2, 3, 4, 5, 6), depth(-7, 11, 13, -17, 19, 23));
    printf("doubles %g\n", many_doubles(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12));
    printf("overflow %g\n", overflow_va(5, 1L, 1.5, 2L, 2.5, 3L, 3.5, 4L, 4.5, 5L, 5.5, 42));
    TwoFloats tf = two_floats(1.5f, 2.5f);
    FloatInt fi = float_int(3.5f, 4);
    DoubleInt di = double_int(5.5, 6);
    IntDouble id2 = int_double(7, 8.5);
    Three t = three('a');
    Thirteen th = thirteen('A');
    Seventeen s = seventeen('0');
    TwoLongs tl = two_longs(1000000000000L, -5);
    TwoDoubles td = two_doubles(0.25, 0.125);
    printf("classes %g %g %g %d %g %d %d %g %c%c%c %c %c %ld %ld %g %g\n", tf.a, tf.b, fi.a, fi.b, di.a, di.b, id2.a, id2.b, t.bytes[0], t.bytes[1], t.bytes[2], th.bytes[12], s.bytes[16], tl.a, tl.b, td.a, td.b);
    printf("take all %g\n", take_all(tf, fi, di, id2, t, th, s, tl, td));
    printf("take results %g\n", take_all(two_floats(1, 2), float_int(3, 4), double_int(5, 6), int_double(7, 8), three(1), thirteen(2), seventeen(3), two_longs(4, 5), two_doubles(6, 7)));
}

static void narrow(void)
{
    volatile unsigned char uc = 250;
    volatile signed char sc = 120;
    volatile unsigned short us = 65530;
    volatile short ss = 32760;
    uc += 10;
    sc += 10;
    us += 10;
    ss += 10;
    printf("wrap %d %d %d %d\n", uc, sc, us, ss);
    unsigned char a = 200, b = 100;
    printf("promote %d %d %d %d\n", a + b, (unsigned char)(a + b), a * b, (a - b - 150) < 0);
    char text[] = { 'a', 'b', 'c', 0 };
    char* p = text;
    *p++ += 1;
    ++*p;
    p[1]--;
    (*p)++;
    printf("text %s %ld\n", text, (long)(p - text));
    short table[5] = { 1, -2, 3 };
    short* q = table + 4;
    *q-- = (short)(table[0] + table[1]);
    q[0] = (short)(q[1] << 3);
    table[table[0]] *= table[2];
    printf("table %d %d %d %d %d %d\n", table[0], table[1], table[2], table[3], table[4], q > table);
    long values[4] = { 0 };
    int i = 0;
    values[i++] = 4;
    values[i] = 7;
    i++;
    values[i++] += 5;
    values[3] = values[0] + values[1] * values[2];
    printf("values %ld %ld %ld %ld %d\n", values[0], values[1], values[2], values[3], i);
    unsigned long big = 0xfedcba9876543210ul;
    printf("bytes %x %x %lx %lx\n", (unsigned char)big, (unsigned short)(big >> 20), big >> 36 << 4, (big & 0xff00ff00ff00ff00ul) | 0x0f);
    int negative = -1;
    unsigned positive = 1;
    printf("signs %d %d %d %d\n", negative < positive, negative < (int)positive, (long)negative < positive, negative >> 31 == -1);
    printf("constants %d %d %lu %ld %d\n", 7 / 2 * 2 + 7 % 2, -7 / 2, sizeof(long[3]) / sizeof(long), 1L << 40, (int)sizeof(Node));
}

static void chains(void)
{
    Node nodes[4];
    memset(nodes, 0, sizeof(nodes));
    for (int i = 0; i < 4; i++)
    {
        nodes[i].next = &nodes[(i + 1) % 4];
        nodes[i].value = (i + 1) * 10;
        nodes[i].range.lo = (short)-i;
        nodes[i].range.hi = (short)(i * i);
        nodes[i].apply = i & 1 ? apply_mul : apply_add;
        for (int j = 0; j < 4; j++) nodes[i].weights[j] = i * 4 + j;
    }
    Node* n = nodes;
    printf("chain %d %d %d %ld %ld\n", n->next->next->value, n->next->range.hi, nodes[3].next->next->range.lo, n->next->next->next->weights[n->next->value / 10], (&nodes[1])->next[1].weights[3]);
    printf("apply %d %d %d\n", n->apply(n, 5), n->next->apply(n->next, 5), nodes[id(2)].next->apply(&nodes[id(1)], nodes[2].range.hi));
    long total = 0;
    for (Node* walk = nodes; total < 300; walk = walk->next)
    {
        total += walk->value + walk->weights[walk->range.hi & 3];
        walk->value += 1;
    }
    printf("walk %ld %d %d\n", total, nodes[0].value, nodes[3].value);
    ptrdiff_t distance = &nodes[3].weights[2] - &nodes[1].weights[0];
    printf("distance %ld %ld %d %d\n", (long)distance, (long)(&nodes[2] - nodes), &nodes[1] > n, n->next == nodes + 1);
    int matrix[3][4];
    for (int i = 0; i < 3; i++) for (int j = 0; j < 4; j++) matrix[i][j] = i * 10 + j;
    int (*row)[4] = matrix + 1;
    printf("matrix %d %d %d %d %zu\n", matrix[2][3], (*row)[2], row[1][1], *(*(matrix + 2) + 1), sizeof(matrix) / sizeof(matrix[0]));
    int which = 2;
    (which > 1 ? &nodes[0] : &nodes[1])->value = 77;
    *(which ? &nodes[2].value : &nodes[3].value) = 88;
    printf("lvalues %d %d\n", nodes[0].value == 77, nodes[2].value);
}

static int nested(int a, int b)
{
    int result = 0;
    for (int i = 0; i < a; i++)
    {
        switch (i % 4)
        {
            case 0:
                for (int j = 0; j < b; j++)
                {
                    if (j == 2) continue;
                    if (j == 5) break;
                    result += j;
                }
                break;
            case 1:
                if (i > 6) goto done;
                result -= i;
                /* fall through */
            case 2:
                result *= 2;
                break;
            default:
            {
                int k = i;
                while (k > 0) { k /= 2; result++; if (result % 17 == 0) break; }
                continue;
            }
        }
        result ^= i;
    }
done:
    return result;
}

static long long_switch(long v)
{
    switch (v)
    {
        case -5000000000L: return 1;
        case 5000000000L: return 2;
        case 0: return 3;
        case 7: case 8: case 9: return 4;
        default: return v > 0 ? 5 : 6;
    }
}

int main(void)
{
    calls();
    narrow();
    chains();
    printf("nested %d %d %d\n", nested(12, 8), nested(5, 3), nested(30, 10));
    printf("long switch %ld %ld %ld %ld %ld %ld\n", long_switch(-5000000000L), long_switch(5000000000L), long_switch(0), long_switch(8), long_switch(10), long_switch(-10));
    return 0;
}
