// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Compile twice, with and without -DBUSTER_PROBE_BODY, and cross-link.
// Force the locals' addresses to escape across a real SysV call boundary.
#include <setjmp.h>
#include <stdalign.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned __int128 Pair;
typedef struct Packet Packet;
struct Packet
{
    uint64_t data[5];
};

typedef struct Small Small;
struct Small
{
    uint64_t value;
    double factor;
};

uint64_t touch(unsigned char* a, uint64_t* b, Small* c, uint64_t* d, unsigned char* e, unsigned char* f,
               uint64_t* g, uint64_t* h, uint64_t x, uint64_t y, uint64_t z);
Packet pack(Packet input, Small mixed, Pair wide, uint64_t seed, ...);
uint64_t pressure(const volatile uint64_t* in, Pair wide);
uint64_t aligned(uint64_t seed);
uint64_t dynamic(uint64_t seed, unsigned n);
uint64_t twice(uint64_t seed);
void resume(jmp_buf env);

#ifdef BUSTER_PROBE_BODY

Packet pack(Packet input, Small mixed, Pair wide, uint64_t seed, ...)
{
    unsigned char a[193];
    uint64_t b = input.data[0] + seed;
    alignas(16) Small c = mixed;
    uint64_t d = input.data[1] ^ (uint64_t)(wide >> 64);
    unsigned char e[17];
    alignas(16) unsigned char f[24];
    uint64_t g = input.data[2];
    uint64_t h = (uint64_t)wide;
    va_list ap;
    va_list saved;
    va_start(ap, seed);
    const uint64_t word = va_arg(ap, uint64_t);
    const double value = va_arg(ap, double);
    va_copy(saved, ap);
    const uint64_t next = va_arg(ap, uint64_t);
    va_end(ap);
    memset(a, (int)(seed & 255), sizeof(a));
    memset(e, (int)(next & 255), sizeof(e));
    memcpy(f, a + 63, sizeof(f));
    const uint64_t k = touch(a, &b, &c, &d, e, f, &g, &h, seed, word, next);
    const uint64_t copy = va_arg(saved, uint64_t);
    const double rest = va_arg(saved, double);
    va_end(saved);
    Packet out;
    out.data[0] = b + d + input.data[3];
    out.data[1] = g ^ (h + input.data[4]);
    out.data[2] = c.value + (uint64_t)(c.factor + value + rest);
    out.data[3] = k + next - copy + a[192];
    out.data[4] = k ^ ((uint64_t)e[16] << 16 | f[23]);
    return out;
}

uint64_t pressure(const volatile uint64_t* in, Pair wide)
{
    unsigned char a[193];
    uint64_t b = in[3];
    alignas(16) Small c = {
        .value = in[7],
        .factor = 31.0,
    };
    uint64_t d = in[6];
    unsigned char e[17];
    alignas(16) unsigned char f[24];
    uint64_t g = in[2];
    uint64_t h = in[0];
    memset(a, 47, sizeof(a));
    memset(e, 89, sizeof(e));
    memcpy(f, a + 99, sizeof(f));
    const uint64_t r0 = in[0];
    const uint64_t r1 = in[1];
    const uint64_t r2 = in[2];
    const uint64_t r3 = in[3];
    const uint64_t r4 = in[4];
    const uint64_t r5 = in[5];
    const uint64_t r6 = in[6];
    const uint64_t r7 = in[7];
    const uint64_t r8 = in[8];
    const uint64_t r9 = in[9];
    const uint64_t r10 = in[10];
    const uint64_t r11 = in[11];
    const uint64_t r12 = in[12];
    const uint64_t r13 = in[13];
    const uint64_t r14 = in[14];
    const uint64_t r15 = in[15];
    const uint64_t k = touch(a, &b, &c, &d, e, f, &g, &h, r4, r5, r6);
    uint64_t sum = ((r0 + k) ^ (r1 + b)) * ((r2 + d) ^ (r3 + h));
    sum += ((r4 + g) ^ (r5 + c.value)) * ((r6 + a[192]) ^ (r7 + e[16]));
    sum += ((r8 + f[23]) ^ (r9 + sum)) * ((r10 + d) ^ (r11 + k));
    sum += ((r12 + g) ^ (r13 + b)) * ((r14 + h) ^ (r15 + c.value));
    sum += (uint64_t)wide ^ (uint64_t)(wide >> 64);
    return sum;
}

uint64_t aligned(uint64_t seed)
{
    alignas(64) unsigned char a[193];
    uint64_t b = seed;
    alignas(16) Small c = {
        .value = 1,
        .factor = 4,
    };
    uint64_t d = seed + 2;
    unsigned char e[17];
    alignas(16) unsigned char f[24];
    uint64_t g = seed + 3;
    uint64_t h = seed + 4;
    memset(a, 1, sizeof(a));
    memset(e, 2, sizeof(e));
    memcpy(f, a + 17, sizeof(f));
    const uint64_t k = touch(a, &b, &c, &d, e, f, &g, &h, 0, 0, 0);
    return k + c.value + b + d + a[192] + e[16] + f[23] + g + h;
}

uint64_t dynamic(uint64_t seed, unsigned n)
{
    unsigned char a[n];
    uint64_t b = seed + 1;
    alignas(16) Small c = {
        .value = 3,
        .factor = 4,
    };
    uint64_t d = seed + 2;
    unsigned char e[17];
    alignas(16) unsigned char f[24];
    uint64_t g = seed + 3;
    uint64_t h = seed + 4;
    memset(a, (int)(seed & 255), n);
    memset(e, 19, sizeof(e));
    memcpy(f, a + 40, sizeof(f));
    const uint64_t k = touch(a, &b, &c, &d, e, f, &g, &h, n, seed, n + 4u);
    return k + c.value + b + d + a[192] + a[n - 1] + e[16] + f[23] + g + h;
}

uint64_t twice(uint64_t seed)
{
    jmp_buf env;
    unsigned char a[193];
    uint64_t b = seed + 1;
    alignas(16) Small c = {
        .value = 7,
        .factor = 6,
    };
    uint64_t d = seed + 2;
    unsigned char e[17];
    alignas(16) unsigned char f[24];
    uint64_t g = seed + 3;
    uint64_t h = seed + 4;
    memset(a, 31, sizeof(a));
    memset(e, 47, sizeof(e));
    memcpy(f, a + 9, sizeof(f));
    const uint64_t k = touch(a, &b, &c, &d, e, f, &g, &h, 11, 12, 13);
    if (setjmp(env) == 0)
    {
        resume(env);
    }
    return k + c.value + b + d + a[192] + e[16] + f[23] + g + h;
}

#else

void resume(jmp_buf env)
{
    longjmp(env, 1);
}

uint64_t touch(unsigned char* a, uint64_t* b, Small* c, uint64_t* d, unsigned char* e, unsigned char* f,
               uint64_t* g, uint64_t* h, uint64_t x, uint64_t y, uint64_t z)
{
    const uintptr_t p[] = {
        (uintptr_t)a,
        (uintptr_t)b,
        (uintptr_t)c,
        (uintptr_t)d,
        (uintptr_t)e,
        (uintptr_t)f,
        (uintptr_t)g,
        (uintptr_t)h,
    };
    const unsigned bytes[] = {
        193,
        8,
        16,
        8,
        17,
        24,
        8,
        8,
    };
    if (((p[2] | p[5]) & 15u) != 0 || ((p[1] | p[3] | p[6] | p[7]) & 7u) != 0 ||
        ((x | y | z) == 0 && (p[0] & 63u) != 0))
    {
        abort();
    }
    for (unsigned i = 0; i < 8; i += 1)
    {
        for (unsigned j = 0; j < i; j += 1)
        {
            if (p[i] + bytes[i] > p[j] && p[j] + bytes[j] > p[i])
            {
                abort();
            }
        }
    }
    const uint64_t k = (a[0] + a[192] + *b + *d + e[0] + e[16] + *g + *h) ^ x ^ y ^ z;
    *b += k;
    *d ^= k;
    c->value += x;
    c->factor += 2.0;
    *g *= k | 1;
    *h += k + z;
    memcpy(a + 159, e, 17);
    memmove(f + 1, f, 23);
    a[192] ^= (unsigned char)k;
    e[16] += (unsigned char)y;
    f[23] += (unsigned char)x;
    return k;
}

int main(void)
{
    uint64_t seed = 15571;
    for (unsigned j = 0; j < 257; j += 1)
    {
        uint64_t input[16];
        for (unsigned k = 0; k < 16; k += 1)
        {
            seed = seed * UINT64_C(6364136223846793005) + 1;
            input[k] = seed;
        }
        const Pair w = ((Pair)input[0] << 64) | input[1];
        const Small c = {
            .value = input[2],
            .factor = (double)j + 0.25,
        };
        Packet p;
        memcpy(&p, input + 3, sizeof(p));
        p = pack(p, c, w, seed, input[11], (double)j + 0.25, input[13], 7.25);
        const uint64_t r = pressure(input, w);
        const uint64_t s = aligned(seed);
        const uint64_t t = dynamic(seed, 193 + j);
        const uint64_t u = twice(seed);
        printf("%u %016lx %016lx %016lx %016lx %016lx %016lx %016lx %016lx %016lx\n",
               j, p.data[0], p.data[1], p.data[2], p.data[3], p.data[4], r, s, t, u);
    }
    return 0;
}
#endif
