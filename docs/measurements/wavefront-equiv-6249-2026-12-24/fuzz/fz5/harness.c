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
long gx, m_gx; int gy, m_gy;
static unsigned char mem[96]; static long trace[128]; static int traced; static int change; static unsigned long seed; static int side;
static void note(long v) { if (traced < 128) trace[traced] = v; traced += 1; }
static unsigned long hash(void) { unsigned long h = (seed + (unsigned long)traced * 977u) * 0x9E3779B97F4A7C15ul; return h ^ h >> 29; }
static void disturb(unsigned long h)
{
    if (change) { for (int i = 0; i < 4; i++) mem[(h >> (8 * i)) % 96] ^= (unsigned char)(h >> (32 + i)); if (side) { m_gx += (long)(h & 7); m_gy ^= (int)h & 1; } else { gx += (long)(h & 7); gy ^= (int)h & 1; } }
}
static long both(long v) { note(v); note(side ? m_gx : gx); note(side ? m_gy : gy); for (int i = 0; i < 12; i++) note(((long*)mem)[i]); unsigned long h = hash(); disturb(h); return h & 1 ? (long)(h % 5) : (long)h; }
long ext(long v) { return both(v); }
long m_ext(long v) { return both(v); }
static void bothp(long* v) { note(v[0]); note(v[1]); note(v[2]); unsigned long h = hash(); disturb(h); if (h & 6) v[(h >> 8) % 3] = h & 8 ? (long)(h >> 50) : (long)h; }
void extp(long* v) { bothp(v); }
void ext32(long* v) { note((long)((unsigned long)v & 31)); note(v[3]); bothp(v); }
void ext64(long* v) { note((long)((unsigned long)v & 63)); note(v[3]); bothp(v); }
void ext128(long* v) { note((long)((unsigned long)v & 127)); note(v[3]); bothp(v); }
void ext256(long* v) { note((long)((unsigned long)v & 255)); note(v[3]); bothp(v); }
void m_ext32(long* v) { note((long)((unsigned long)v & 31)); note(v[3]); bothp(v); }
void m_ext64(long* v) { note((long)((unsigned long)v & 63)); note(v[3]); bothp(v); }
void m_ext128(long* v) { note((long)((unsigned long)v & 127)); note(v[3]); bothp(v); }
void m_ext256(long* v) { note((long)((unsigned long)v & 255)); note(v[3]); bothp(v); }
void m_extp(long* v) { bothp(v); }
void* m_memcpy(void* a, const void* b, size_t n) { return memmove(a, b, n); }
void* m_memmove(void* a, const void* b, size_t n) { return memmove(a, b, n); }
void* m_memset(void* a, int b, size_t n) { return memset(a, b, n); }
#include <stdarg.h>
static long bothv(int n, va_list v)
{
    int code = n >> 4;
    note(n);
    for (int i = 0; i < (n & 15); i++, code /= 5) { switch (code % 5) { case 0: note(va_arg(v, int)); break; case 1: note(va_arg(v, long)); break; case 2: { double d = va_arg(v, double); long l; memcpy(&l, &d, 8); if (d != d) l = 1; note(l); } break; case 3: note(va_arg(v, unsigned)); break; default: note((long)va_arg(v, unsigned long)); } }
    unsigned long h = hash(); disturb(h); return (long)h;
}
long vx(int n, ...) { va_list v; va_start(v, n); long r = bothv(n, v); va_end(v); return r; }
long m_vx(int n, ...) { va_list v; va_start(v, n); long r = bothv(n, v); va_end(v); return r; }
int m_memcmp(const void* a, const void* b, size_t n) { return memcmp(a, b, n); }
size_t m_strlen(const char* a) { return strlen(a); }
int m_strcmp(const char* a, const char* b) { return strcmp(a, b); }
int m_abs(int a) { return abs(a); }
long m_labs(long a) { return labs(a); }
__int128 __divti3(__int128, __int128); __int128 m___divti3(__int128 a, __int128 b) { return __divti3(a, b); }
__int128 __modti3(__int128, __int128); __int128 m___modti3(__int128 a, __int128 b) { return __modti3(a, b); }
unsigned __int128 __udivti3(unsigned __int128, unsigned __int128); unsigned __int128 m___udivti3(unsigned __int128 a, unsigned __int128 b) { return __udivti3(a, b); }
unsigned __int128 __umodti3(unsigned __int128, unsigned __int128); unsigned __int128 m___umodti3(unsigned __int128 a, unsigned __int128 b) { return __umodti3(a, b); }
static sigjmp_buf out;
static void bad(int s) { siglongjmp(out, s); }
int main(int argc, char** argv)
{
    int runs = atoi(argv[1]);
    signal(SIGILL, bad); signal(SIGFPE, bad); signal(SIGSEGV, bad); signal(SIGTRAP, bad); signal(SIGBUS, bad);
    for (int k = 2; k < argc; k++)
    {
        int i = atoi(argv[k]); int differs = 0; int ran = 0; int stop = 0;
        for (int n = 0; n < runs && !differs && !stop; n++)
        {
            unsigned char first[96], a[96]; long ta[128];
            for (int j = 0; j < 12; j++) ((long*)first)[j] = val();
            long x = val(), y = val(); int c = (int)val(); unsigned d = (unsigned)val();
            long* p = (long*)(mem + 8 * (rnd() % 4)); int* q = (int*)(mem + 8 * (rnd() % 4)); unsigned char* r = mem + rnd() % 40;
            if (copies[i]) q = (int*)((char*)p + 16 * (long)(rnd() % 3)); // no partial overlap
            if (truth[i]) c = (c & 1) | (int)(rnd() << 8); // the upper bits say nothing
            long g0 = val(); int g1 = (int)val();
            seed = rnd(); change = rnd() % 3 == 0;
            memcpy(mem, first, 96); traced = 0; gx = m_gx = g0; gy = m_gy = g1; side = 0;
            volatile long ra = 0, rb = 0; volatile int trap = 0;
            if (sigsetjmp(out, 1) == 0) ra = A[i](x, y, c, d, p, q, r); else trap = 1;
            if (trap) { stop = stat[i]; continue; }
            memcpy(a, mem, 96); memcpy(ta, trace, sizeof(ta)); int na = traced;
            memcpy(mem, first, 96); traced = 0; side = 1;
            if (sigsetjmp(out, 1) == 0) rb = B[i](x, y, c, d, p, q, r); else trap = 1;
            ran++;
            unsigned long mask = size[i] == 8 ? ~0ul : (1ul << 8 * size[i]) - 1;
            differs = trap || (((unsigned long)ra ^ (unsigned long)rb) & mask) != 0 || memcmp(a, mem, 96) != 0 || gx != m_gx || gy != m_gy || na != traced || memcmp(ta, trace, (na < 128 ? na : 128) * 8) != 0;
        }
        printf("%d %d %d\n", i, ran, differs);
    }
    return 0;
}
