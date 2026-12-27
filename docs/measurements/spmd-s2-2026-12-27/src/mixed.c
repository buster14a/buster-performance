// Compare the entire output, including inactive lanes, and the final carries.
// Compile twice. REF is the UBSan serial oracle, WIDTH selects an explicit gang.
#ifdef REF
#define _Foreach for
#define _Gang(...)
#define NAME(x) serial_##x
#else
#define NAME(x) x
#endif

typedef unsigned long Word;

Word NAME(casts)(Word* out, const Word* x, const int* y, unsigned n)
{
    Word last = 439;
    _Foreach (unsigned i = 0; i < n; ++i) _Gang(WIDTH)
    {
        const Word a = x[i];
        const double d = (double)a;
        const float f = (float)y[i];
        if (d >= 1.0 && f <= -1.0f)
        {
            // The divisor is at least two, even when d rounded up to 2^64.
            const double q = d / (1.0 - (double)f);
            const Word v = (Word)q;
            out[i] = v;
            if ((long)v < y[i] || v > 20000)
            {
                last = v;
            }
        }
        else
        {
            const float u = (float)(unsigned)a;
            out[i] = u > 5.0f ? (Word)u : (Word)i;
        }
    }
    return last;
}

Word NAME(unord)(Word* out, const double* x, const double* y, unsigned n)
{
    Word s = 601, last = 429;
    _Foreach (unsigned i = 0; i < n; ++i) _Gang(WIDTH)
    {
        const double a = x[i], b = y[i];
        unsigned v = (a != b) + 2 * (a == b) + 4 * (a < b) + 8 * (a <= b) + 16 * (a > b) + 32 * (a >= b);
        if ((a == a && b == b) || i == 44)
        {
            v += 64;
        }
        else
        {
            v += 128;
        }
        s += v;
        if (a != a)
        {
            continue;
        }
        out[i] = v;
        if (b != b)
        {
            last = i;
        }
        else if (a > 0.0 && a <= b)
        {
            last = v;
        }
    }
    return s ^ last;
}

Word NAME(many)(Word* out, const Word* x, const int* y, unsigned n)
{
    Word s = 7, v = 0x45667777u, last = 9;
    _Foreach (unsigned i = 0; i < n; ++i) _Gang(WIDTH)
    {
        const Word a = x[i];
        const long b = y[i];
        Word w = b >= 0 ? a : ~a;
        if ((a & 32) != 0 && b >= 60)
        {
            s += w;
            out[i] = a;
        }
        else if (b < 7 || a < 9)
        {
            if (i % 2 == 1)
            {
                last = (Word)b;
            }
            w *= 0x5ff15f5fful;
        }
        else
        {
            if (w % 4 == 1)
            {
                continue;
            }
            v ^= w;
            w += b;
        }
        if (i % 32 == 31)
        {
            last = w;
        }
        w += i;
        s -= w;
        out[i] = w;
        v ^= a + (i > 127);
        if (y[i] < -15)
        {
            last = i;
        }
    }
    return s ^ (v + last);
}

#ifdef REF
#include <math.h>
#include <stdio.h>
#include <string.h>
Word casts(Word*, const Word*, const int*, unsigned);
Word unord(Word*, const double*, const double*, unsigned);
Word many(Word*, const Word*, const int*, unsigned);

static Word state = 1377181279;

static Word next(void)
{
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

static double value(void)
{
    static const double values[] = { NAN, -NAN, 0.0, -0.0, -1.0, 1.0, -INFINITY, INFINITY, 2e50, -1e-100, 1.3, -1.3 };
    return values[next() % 12];
}

enum { LEN = 336 };
static Word x[LEN], got[LEN], want[LEN];
static int y[LEN];
static double dx[LEN], dy[LEN];

#define CHECK(name, a, b) do { \
    memset(got, 0xd5, sizeof(got)); \
    memset(want, 0xd5, sizeof(want)); \
    const Word u = serial_##name(want, a, b, n); \
    const Word v = name(got, a, b, n); \
    if (u != v || memcmp(got, want, sizeof(got)) != 0) \
    { \
        printf(#name " round %u n %u expected %lx got %lx\n", p, n, u, v); \
        return 1; \
    } \
    checks += 1; \
} while (0)

int main(void)
{
    unsigned checks = 0;
    for (unsigned p = 0; p < 6; ++p)
    {
        for (unsigned j = 0; j < LEN; ++j)
        {
            x[j] = j % 11 == 0 ? (j % 2 ? ~0ul : j % 7u) : next();
            y[j] = p % 2 ? (int)next() : (int)(next() % 1234) - 604;
            dx[j] = value();
            dy[j] = value();
        }
        for (unsigned n = 0; n < LEN; ++n)
        {
            CHECK(casts, x, y);
            CHECK(unord, dx, dy);
            CHECK(many, x, y);
        }
    }
    printf("%u mixed function results PASS\n", checks);
    return 0;
}
#endif
