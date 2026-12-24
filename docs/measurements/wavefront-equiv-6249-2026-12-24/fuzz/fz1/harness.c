#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long rs = 88172645463325252ul;
static unsigned long rnd(void) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return rs * 0x2545F4914F6CDD1Dul; }
static long val(void)
{
    static const long edge[] = { 0, 1, -1, 2, 3, 4, 5, 7, 8, 127, 128, -128, 255, 256, 32767, 32768, 65535, 0x7fffffff, 0x80000000, 0xffffffff, -0x80000000l, 0x100000000, 0x7fffffffffffffff, (long)0x8000000000000000ul };
    unsigned long r = rnd();
    return r % 3 ? edge[(r >> 8) % 24] : r % 2 ? (long)rnd() : (long)(rnd() >> (rnd() & 63));
}
static unsigned char mem[96]; static long trace[64]; static int traced; static int change; static unsigned long seed;
static long both(long v)
{
    if (traced < 64) trace[traced] = v;
    traced += 1;
    unsigned long h = (seed + (unsigned long)traced * 977u) * 0x9E3779B97F4A7C15ul; h ^= h >> 29;
    if (change) for (int i = 0; i < 4; i++) mem[(h >> (8 * i)) % 96] ^= (unsigned char)(h >> (32 + i));
    return h & 1 ? (long)(h % 5) : (long)h;
}
long ext(long v) { return both(v); }
long m_ext(long v) { return both(v); }
static sigjmp_buf out;
static void bad(int s) { siglongjmp(out, s); }
int main(int argc, char** argv)
{
    int runs = atoi(argv[1]);
    signal(SIGILL, bad); signal(SIGFPE, bad); signal(SIGSEGV, bad); signal(SIGTRAP, bad);
    for (int k = 2; k < argc; k++)
    {
        int i = atoi(argv[k]); int differs = 0; int ran = 0;
        for (int n = 0; n < runs && !differs; n++)
        {
            unsigned char first[96], a[96]; long ta[64];
            for (int j = 0; j < 12; j++) ((long*)first)[j] = val();
            long x = val(), y = val(); int c = (int)val(); unsigned d = (unsigned)val();
            // pointers that often overlap, as a program could have them
            long* p = (long*)(mem + 8 * (rnd() % 4)); int* q = (int*)(mem + 4 * (rnd() % 8)); unsigned char* r = mem + rnd() % 40;
            seed = rnd(); change = rnd() % 3 == 0;
            memcpy(mem, first, 96); traced = 0;
            volatile long ra = 0, rb = 0; volatile int trap = 0;
            if (sigsetjmp(out, 1) == 0) ra = A[i](x, y, c, d, p, q, r); else trap = 1;
            if (trap) continue;
            memcpy(a, mem, 96); memcpy(ta, trace, sizeof(ta)); int na = traced;
            memcpy(mem, first, 96); traced = 0;
            if (sigsetjmp(out, 1) == 0) rb = B[i](x, y, c, d, p, q, r); else trap = 1;
            ran++;
            differs = trap || ra != rb || memcmp(a, mem, 96) != 0 || na != traced || memcmp(ta, trace, (na < 64 ? na : 64) * 8) != 0;
        }
        printf("%d %d %d\n", i, ran, differs);
    }
    return 0;
}
