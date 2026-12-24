#include <setjmp.h>
#include <signal.h>
#include <stdarg.h>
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
static unsigned long start(int k) { rs = 88172645463325252ul + (unsigned long)k * 0x9E3779B97F4A7C15ul; if (rs == 0) rs = 1; for (int i = 0; i < 4; i++) rnd(); return rs; }
static long trace[256], kept[256]; static int traced, kept_count; static volatile int trap; static sigjmp_buf out;
static void note_l(long v) { if (traced < 256) trace[traced] = v; traced += 1; }
static void note_d(double v) { long x; memcpy(&x, &v, 8); note_l(x); }
static void mix(void) { for (int i = traced > 20 ? traced - 20 : 0; i < traced && i < 256; i++) rs = (rs ^ (unsigned long)trace[i]) * 0x9E3779B97F4A7C15ul | 1; }
static void keep(void) { memcpy(kept, trace, sizeof(kept)); kept_count = traced; }
static int differ(void) { return kept_count != traced || memcmp(kept, trace, (size_t)(traced < 256 ? traced : 256) * 8) != 0; }
static void bad(int s) { siglongjmp(out, s); }
static void catch(void) { signal(SIGILL, bad); signal(SIGFPE, bad); signal(SIGSEGV, bad); signal(SIGTRAP, bad); signal(SIGBUS, bad); }
void* m_memcpy(void* a, const void* b, size_t n) { return memmove(a, b, n); }
void* m_memmove(void* a, const void* b, size_t n) { return memmove(a, b, n); }
void* m_memset(void* a, int b, size_t n) { return memset(a, b, n); }
