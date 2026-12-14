/* Harness for the array-loop kernels. Always built by clang -O2; the kernels' unit is the
   compiler under test's. Usage: harness NAME REPS   (REPS 0 calibrates to about 40 ms)
   Prints: name elements reps seconds ns_per_element digest */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "kernels.h"

enum
{
    BYTES = 8192,
    N_U8 = BYTES,
    N_I16 = BYTES / 2,
    N_I32 = BYTES / 4,
    N_U64 = BYTES / 8,
    N_AOS = BYTES / 16,
    N_RGB = 2730,
    N_MAT = 32,
};

static uint8_t *a8, *b8, *d8, *f8, *rgb8, *g8;
static int16_t *a16, *b16;
static int32_t *a32, *b32, *d32, *p32;
static uint64_t *a64;
static float *af, *bf, *df, *yf, *ma, *mb, *mc;
static Particle *aos;
static uint32_t hist[256];
static uint32_t crc_table[256];
static uint32_t *du32;

static uint64_t rng_state;
static uint64_t rng(void)
{
    uint64_t x = rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng_state = x;
    return x * 0x2545F4914F6CDD1Dull;
}

static void *buffer(size_t bytes)
{
    void *p = aligned_alloc(64, (bytes + 63) & ~(size_t)63);
    if (!p)
    {
        abort();
    }
    return p;
}

static uint64_t digest_bytes(uint64_t h, const void *p, size_t bytes)
{
    const uint8_t *b = p;
    for (size_t i = 0; i < bytes; i += 1)
    {
        h = (h ^ b[i]) * 0x100000001B3ull;
    }
    return h;
}

static void initialize(void)
{
    rng_state = 0x9E3779B97F4A7C15ull;
    for (size_t i = 0; i < N_U8; i += 1)
    {
        a8[i] = (uint8_t)rng();
        b8[i] = (uint8_t)rng();
        d8[i] = 0;
        f8[i] = (uint8_t)(rng() % 200);
    }
    f8[N_U8 - 1] = 250;
    for (size_t i = 0; i < 3 * N_RGB; i += 1)
    {
        rgb8[i] = (uint8_t)rng();
    }
    memset(g8, 0, N_RGB);
    for (size_t i = 0; i < N_I16; i += 1)
    {
        a16[i] = (int16_t)(rng() % 2001) - 1000;
        b16[i] = (int16_t)(rng() % 2001) - 1000;
    }
    for (size_t i = 0; i < N_I32; i += 1)
    {
        a32[i] = (int32_t)(rng() >> 33) - (1 << 30);
        b32[i] = (int32_t)(rng() >> 33) - (1 << 30);
        d32[i] = 0;
        p32[i] = (int32_t)(rng() & 0xffff);
        af[i] = (float)(rng() % 2000) / 1000.0f - 1.0f;
        bf[i] = (float)(rng() % 2000) / 1000.0f - 1.0f;
        yf[i] = (float)(rng() % 2000) / 1000.0f - 1.0f;
        df[i] = 0.0f;
        du32[i] = 0;
    }
    for (size_t i = 0; i < N_U64; i += 1)
    {
        a64[i] = rng();
    }
    for (size_t i = 0; i < N_AOS; i += 1)
    {
        aos[i].x = (int32_t)(rng() >> 40) - (1 << 23);
        aos[i].y = (int32_t)rng();
        aos[i].w = (int32_t)(rng() % 1000);
        aos[i].pad = 0;
    }
    for (size_t i = 0; i < N_MAT * N_MAT; i += 1)
    {
        ma[i] = (float)(rng() % 2000) / 1000.0f - 1.0f;
        mb[i] = (float)(rng() % 2000) / 1000.0f - 1.0f;
        mc[i] = 0.0f;
    }
    memset(hist, 0, sizeof(hist));
    for (uint32_t i = 0; i < 256; i += 1)
    {
        uint32_t c = i;
        for (int k = 0; k < 8; k += 1)
        {
            c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1)));
        }
        crc_table[i] = c;
    }
}

static uint64_t bits_of_float(float f)
{
    uint32_t u;
    memcpy(&u, &f, sizeof(u));
    return u;
}

typedef struct Kernel
{
    const char *name;
    uint64_t (*run)(void);
    size_t elements;
} Kernel;

int64_t base_default_k_sum_i32(const int32_t *a, size_t n);
uint32_t base_default_k_sum_u8(const uint8_t *a, size_t n);
uint32_t base_default_k_dot_i16(const int16_t *a, const int16_t *b, size_t n);
int32_t base_default_k_max_i32(const int32_t *a, size_t n);
size_t base_default_k_count_eq_u8(const uint8_t *a, size_t n, uint8_t v);
int64_t base_default_k_cond_sum_i32(const int32_t *a, size_t n, int32_t t);
uint64_t base_default_k_popcount_u64(const uint64_t *a, size_t n);
int64_t base_default_k_aos_sum(const Particle *p, size_t n);
void base_default_k_add_i32(int32_t *d, const int32_t *a, const int32_t *b, size_t n);
void base_default_k_saxpy_f32(float *y, const float *x, float k, size_t n);
void base_default_k_scale_u8(uint8_t *d, const uint8_t *s, unsigned k, size_t n);
void base_default_k_blend_u8(uint8_t *d, const uint8_t *a, const uint8_t *b, unsigned alpha, size_t n);
void base_default_k_clamp_i32(int32_t *d, const int32_t *a, int lo, int hi, int n);
void base_default_k_i32_to_f32(float *d, const int32_t *a, float k, size_t n);
void base_default_k_fill_u32(uint32_t *d, uint32_t v, size_t n);
void base_default_k_copy_u8(uint8_t *d, const uint8_t *s, size_t n);
void base_default_k_stencil3_u8(uint8_t *d, const uint8_t *s, size_t n);
void base_default_k_rgb_to_gray(uint8_t *g, const uint8_t *rgb, int n);
void base_default_k_matmul_f32(float *c, const float *a, const float *b, size_t n);
float base_default_k_dot_f32(const float *a, const float *b, size_t n);
void base_default_k_prefix_sum_i32(int32_t *a, size_t n);
void base_default_k_histogram_u8(uint32_t *h, const uint8_t *a, size_t n);
size_t base_default_k_find_u8(const uint8_t *a, size_t n, uint8_t v);
uint32_t base_default_k_crc32_table(const uint8_t *a, size_t n, const uint32_t *t);
uint32_t base_default_k_fnv1a(const uint8_t *a, size_t n);
static uint64_t base_default_run_sum_i32(void) { return (uint64_t)base_default_k_sum_i32(a32, N_I32); }
static uint64_t base_default_run_sum_u8(void) { return base_default_k_sum_u8(a8, N_U8); }
static uint64_t base_default_run_dot_i16(void) { return base_default_k_dot_i16(a16, b16, N_I16); }
static uint64_t base_default_run_max_i32(void) { return (uint64_t)(int64_t)base_default_k_max_i32(a32, N_I32); }
static uint64_t base_default_run_count_eq_u8(void) { return base_default_k_count_eq_u8(a8, N_U8, 77); }
static uint64_t base_default_run_cond_sum_i32(void) { return (uint64_t)base_default_k_cond_sum_i32(a32, N_I32, 12345); }
static uint64_t base_default_run_popcount_u64(void) { return base_default_k_popcount_u64(a64, N_U64); }
static uint64_t base_default_run_aos_sum(void) { return (uint64_t)base_default_k_aos_sum(aos, N_AOS); }
static uint64_t base_default_run_add_i32(void) { base_default_k_add_i32(d32, a32, b32, N_I32); return 0; }
static uint64_t base_default_run_saxpy_f32(void) { base_default_k_saxpy_f32(yf, af, 0.001f, N_I32); return 0; }
static uint64_t base_default_run_scale_u8(void) { base_default_k_scale_u8(d8, a8, 181, N_U8); return 0; }
static uint64_t base_default_run_blend_u8(void) { base_default_k_blend_u8(d8, a8, b8, 77, N_U8); return 0; }
static uint64_t base_default_run_clamp_i32(void) { base_default_k_clamp_i32(d32, a32, -100000000, 100000000, N_I32); return 0; }
static uint64_t base_default_run_i32_to_f32(void) { base_default_k_i32_to_f32(df, a32, 0.5f, N_I32); return 0; }
static uint64_t base_default_run_fill_u32(void) { base_default_k_fill_u32(du32, 0xA5A5A5A5u, N_I32); return 0; }
static uint64_t base_default_run_copy_u8(void) { base_default_k_copy_u8(d8, a8, N_U8); return 0; }
static uint64_t base_default_run_stencil3_u8(void) { base_default_k_stencil3_u8(d8, a8, N_U8); return 0; }
static uint64_t base_default_run_rgb_to_gray(void) { base_default_k_rgb_to_gray(g8, rgb8, N_RGB); return 0; }
static uint64_t base_default_run_matmul_f32(void) { memset(mc, 0, N_MAT * N_MAT * sizeof(float)); base_default_k_matmul_f32(mc, ma, mb, N_MAT); return 0; }
static uint64_t base_default_run_dot_f32(void) { return bits_of_float(base_default_k_dot_f32(af, bf, N_I32)); }
static uint64_t base_default_run_prefix_sum_i32(void) { base_default_k_prefix_sum_i32(p32, N_I32); return 0; }
static uint64_t base_default_run_histogram_u8(void) { base_default_k_histogram_u8(hist, a8, N_U8); return 0; }
static uint64_t base_default_run_find_u8(void) { return base_default_k_find_u8(f8, N_U8, 250); }
static uint64_t base_default_run_crc32_table(void) { return base_default_k_crc32_table(a8, N_U8, crc_table); }
static uint64_t base_default_run_fnv1a(void) { return base_default_k_fnv1a(a8, N_U8); }

static const Kernel base_default[] =
{
    { "sum_i32", base_default_run_sum_i32, N_I32 },
    { "sum_u8", base_default_run_sum_u8, N_U8 },
    { "dot_i16", base_default_run_dot_i16, N_I16 },
    { "max_i32", base_default_run_max_i32, N_I32 },
    { "count_eq_u8", base_default_run_count_eq_u8, N_U8 },
    { "cond_sum_i32", base_default_run_cond_sum_i32, N_I32 },
    { "popcount_u64", base_default_run_popcount_u64, N_U64 },
    { "aos_sum", base_default_run_aos_sum, N_AOS },
    { "add_i32", base_default_run_add_i32, N_I32 },
    { "saxpy_f32", base_default_run_saxpy_f32, N_I32 },
    { "scale_u8", base_default_run_scale_u8, N_U8 },
    { "blend_u8", base_default_run_blend_u8, N_U8 },
    { "clamp_i32", base_default_run_clamp_i32, N_I32 },
    { "i32_to_f32", base_default_run_i32_to_f32, N_I32 },
    { "fill_u32", base_default_run_fill_u32, N_I32 },
    { "copy_u8", base_default_run_copy_u8, N_U8 },
    { "stencil3_u8", base_default_run_stencil3_u8, N_U8 - 2 },
    { "rgb_to_gray", base_default_run_rgb_to_gray, N_RGB },
    { "matmul_f32", base_default_run_matmul_f32, N_MAT * N_MAT * N_MAT },
    { "dot_f32", base_default_run_dot_f32, N_I32 },
    { "prefix_sum_i32", base_default_run_prefix_sum_i32, N_I32 - 1 },
    { "histogram_u8", base_default_run_histogram_u8, N_U8 },
    { "find_u8", base_default_run_find_u8, N_U8 },
    { "crc32_table", base_default_run_crc32_table, N_U8 },
    { "fnv1a", base_default_run_fnv1a, N_U8 },
};
int64_t head_default_k_sum_i32(const int32_t *a, size_t n);
uint32_t head_default_k_sum_u8(const uint8_t *a, size_t n);
uint32_t head_default_k_dot_i16(const int16_t *a, const int16_t *b, size_t n);
int32_t head_default_k_max_i32(const int32_t *a, size_t n);
size_t head_default_k_count_eq_u8(const uint8_t *a, size_t n, uint8_t v);
int64_t head_default_k_cond_sum_i32(const int32_t *a, size_t n, int32_t t);
uint64_t head_default_k_popcount_u64(const uint64_t *a, size_t n);
int64_t head_default_k_aos_sum(const Particle *p, size_t n);
void head_default_k_add_i32(int32_t *d, const int32_t *a, const int32_t *b, size_t n);
void head_default_k_saxpy_f32(float *y, const float *x, float k, size_t n);
void head_default_k_scale_u8(uint8_t *d, const uint8_t *s, unsigned k, size_t n);
void head_default_k_blend_u8(uint8_t *d, const uint8_t *a, const uint8_t *b, unsigned alpha, size_t n);
void head_default_k_clamp_i32(int32_t *d, const int32_t *a, int lo, int hi, int n);
void head_default_k_i32_to_f32(float *d, const int32_t *a, float k, size_t n);
void head_default_k_fill_u32(uint32_t *d, uint32_t v, size_t n);
void head_default_k_copy_u8(uint8_t *d, const uint8_t *s, size_t n);
void head_default_k_stencil3_u8(uint8_t *d, const uint8_t *s, size_t n);
void head_default_k_rgb_to_gray(uint8_t *g, const uint8_t *rgb, int n);
void head_default_k_matmul_f32(float *c, const float *a, const float *b, size_t n);
float head_default_k_dot_f32(const float *a, const float *b, size_t n);
void head_default_k_prefix_sum_i32(int32_t *a, size_t n);
void head_default_k_histogram_u8(uint32_t *h, const uint8_t *a, size_t n);
size_t head_default_k_find_u8(const uint8_t *a, size_t n, uint8_t v);
uint32_t head_default_k_crc32_table(const uint8_t *a, size_t n, const uint32_t *t);
uint32_t head_default_k_fnv1a(const uint8_t *a, size_t n);
static uint64_t head_default_run_sum_i32(void) { return (uint64_t)head_default_k_sum_i32(a32, N_I32); }
static uint64_t head_default_run_sum_u8(void) { return head_default_k_sum_u8(a8, N_U8); }
static uint64_t head_default_run_dot_i16(void) { return head_default_k_dot_i16(a16, b16, N_I16); }
static uint64_t head_default_run_max_i32(void) { return (uint64_t)(int64_t)head_default_k_max_i32(a32, N_I32); }
static uint64_t head_default_run_count_eq_u8(void) { return head_default_k_count_eq_u8(a8, N_U8, 77); }
static uint64_t head_default_run_cond_sum_i32(void) { return (uint64_t)head_default_k_cond_sum_i32(a32, N_I32, 12345); }
static uint64_t head_default_run_popcount_u64(void) { return head_default_k_popcount_u64(a64, N_U64); }
static uint64_t head_default_run_aos_sum(void) { return (uint64_t)head_default_k_aos_sum(aos, N_AOS); }
static uint64_t head_default_run_add_i32(void) { head_default_k_add_i32(d32, a32, b32, N_I32); return 0; }
static uint64_t head_default_run_saxpy_f32(void) { head_default_k_saxpy_f32(yf, af, 0.001f, N_I32); return 0; }
static uint64_t head_default_run_scale_u8(void) { head_default_k_scale_u8(d8, a8, 181, N_U8); return 0; }
static uint64_t head_default_run_blend_u8(void) { head_default_k_blend_u8(d8, a8, b8, 77, N_U8); return 0; }
static uint64_t head_default_run_clamp_i32(void) { head_default_k_clamp_i32(d32, a32, -100000000, 100000000, N_I32); return 0; }
static uint64_t head_default_run_i32_to_f32(void) { head_default_k_i32_to_f32(df, a32, 0.5f, N_I32); return 0; }
static uint64_t head_default_run_fill_u32(void) { head_default_k_fill_u32(du32, 0xA5A5A5A5u, N_I32); return 0; }
static uint64_t head_default_run_copy_u8(void) { head_default_k_copy_u8(d8, a8, N_U8); return 0; }
static uint64_t head_default_run_stencil3_u8(void) { head_default_k_stencil3_u8(d8, a8, N_U8); return 0; }
static uint64_t head_default_run_rgb_to_gray(void) { head_default_k_rgb_to_gray(g8, rgb8, N_RGB); return 0; }
static uint64_t head_default_run_matmul_f32(void) { memset(mc, 0, N_MAT * N_MAT * sizeof(float)); head_default_k_matmul_f32(mc, ma, mb, N_MAT); return 0; }
static uint64_t head_default_run_dot_f32(void) { return bits_of_float(head_default_k_dot_f32(af, bf, N_I32)); }
static uint64_t head_default_run_prefix_sum_i32(void) { head_default_k_prefix_sum_i32(p32, N_I32); return 0; }
static uint64_t head_default_run_histogram_u8(void) { head_default_k_histogram_u8(hist, a8, N_U8); return 0; }
static uint64_t head_default_run_find_u8(void) { return head_default_k_find_u8(f8, N_U8, 250); }
static uint64_t head_default_run_crc32_table(void) { return head_default_k_crc32_table(a8, N_U8, crc_table); }
static uint64_t head_default_run_fnv1a(void) { return head_default_k_fnv1a(a8, N_U8); }

static const Kernel head_default[] =
{
    { "sum_i32", head_default_run_sum_i32, N_I32 },
    { "sum_u8", head_default_run_sum_u8, N_U8 },
    { "dot_i16", head_default_run_dot_i16, N_I16 },
    { "max_i32", head_default_run_max_i32, N_I32 },
    { "count_eq_u8", head_default_run_count_eq_u8, N_U8 },
    { "cond_sum_i32", head_default_run_cond_sum_i32, N_I32 },
    { "popcount_u64", head_default_run_popcount_u64, N_U64 },
    { "aos_sum", head_default_run_aos_sum, N_AOS },
    { "add_i32", head_default_run_add_i32, N_I32 },
    { "saxpy_f32", head_default_run_saxpy_f32, N_I32 },
    { "scale_u8", head_default_run_scale_u8, N_U8 },
    { "blend_u8", head_default_run_blend_u8, N_U8 },
    { "clamp_i32", head_default_run_clamp_i32, N_I32 },
    { "i32_to_f32", head_default_run_i32_to_f32, N_I32 },
    { "fill_u32", head_default_run_fill_u32, N_I32 },
    { "copy_u8", head_default_run_copy_u8, N_U8 },
    { "stencil3_u8", head_default_run_stencil3_u8, N_U8 - 2 },
    { "rgb_to_gray", head_default_run_rgb_to_gray, N_RGB },
    { "matmul_f32", head_default_run_matmul_f32, N_MAT * N_MAT * N_MAT },
    { "dot_f32", head_default_run_dot_f32, N_I32 },
    { "prefix_sum_i32", head_default_run_prefix_sum_i32, N_I32 - 1 },
    { "histogram_u8", head_default_run_histogram_u8, N_U8 },
    { "find_u8", head_default_run_find_u8, N_U8 },
    { "crc32_table", head_default_run_crc32_table, N_U8 },
    { "fnv1a", head_default_run_fnv1a, N_U8 },
};
int64_t base_unroll_k_sum_i32(const int32_t *a, size_t n);
uint32_t base_unroll_k_sum_u8(const uint8_t *a, size_t n);
uint32_t base_unroll_k_dot_i16(const int16_t *a, const int16_t *b, size_t n);
int32_t base_unroll_k_max_i32(const int32_t *a, size_t n);
size_t base_unroll_k_count_eq_u8(const uint8_t *a, size_t n, uint8_t v);
int64_t base_unroll_k_cond_sum_i32(const int32_t *a, size_t n, int32_t t);
uint64_t base_unroll_k_popcount_u64(const uint64_t *a, size_t n);
int64_t base_unroll_k_aos_sum(const Particle *p, size_t n);
void base_unroll_k_add_i32(int32_t *d, const int32_t *a, const int32_t *b, size_t n);
void base_unroll_k_saxpy_f32(float *y, const float *x, float k, size_t n);
void base_unroll_k_scale_u8(uint8_t *d, const uint8_t *s, unsigned k, size_t n);
void base_unroll_k_blend_u8(uint8_t *d, const uint8_t *a, const uint8_t *b, unsigned alpha, size_t n);
void base_unroll_k_clamp_i32(int32_t *d, const int32_t *a, int lo, int hi, int n);
void base_unroll_k_i32_to_f32(float *d, const int32_t *a, float k, size_t n);
void base_unroll_k_fill_u32(uint32_t *d, uint32_t v, size_t n);
void base_unroll_k_copy_u8(uint8_t *d, const uint8_t *s, size_t n);
void base_unroll_k_stencil3_u8(uint8_t *d, const uint8_t *s, size_t n);
void base_unroll_k_rgb_to_gray(uint8_t *g, const uint8_t *rgb, int n);
void base_unroll_k_matmul_f32(float *c, const float *a, const float *b, size_t n);
float base_unroll_k_dot_f32(const float *a, const float *b, size_t n);
void base_unroll_k_prefix_sum_i32(int32_t *a, size_t n);
void base_unroll_k_histogram_u8(uint32_t *h, const uint8_t *a, size_t n);
size_t base_unroll_k_find_u8(const uint8_t *a, size_t n, uint8_t v);
uint32_t base_unroll_k_crc32_table(const uint8_t *a, size_t n, const uint32_t *t);
uint32_t base_unroll_k_fnv1a(const uint8_t *a, size_t n);
static uint64_t base_unroll_run_sum_i32(void) { return (uint64_t)base_unroll_k_sum_i32(a32, N_I32); }
static uint64_t base_unroll_run_sum_u8(void) { return base_unroll_k_sum_u8(a8, N_U8); }
static uint64_t base_unroll_run_dot_i16(void) { return base_unroll_k_dot_i16(a16, b16, N_I16); }
static uint64_t base_unroll_run_max_i32(void) { return (uint64_t)(int64_t)base_unroll_k_max_i32(a32, N_I32); }
static uint64_t base_unroll_run_count_eq_u8(void) { return base_unroll_k_count_eq_u8(a8, N_U8, 77); }
static uint64_t base_unroll_run_cond_sum_i32(void) { return (uint64_t)base_unroll_k_cond_sum_i32(a32, N_I32, 12345); }
static uint64_t base_unroll_run_popcount_u64(void) { return base_unroll_k_popcount_u64(a64, N_U64); }
static uint64_t base_unroll_run_aos_sum(void) { return (uint64_t)base_unroll_k_aos_sum(aos, N_AOS); }
static uint64_t base_unroll_run_add_i32(void) { base_unroll_k_add_i32(d32, a32, b32, N_I32); return 0; }
static uint64_t base_unroll_run_saxpy_f32(void) { base_unroll_k_saxpy_f32(yf, af, 0.001f, N_I32); return 0; }
static uint64_t base_unroll_run_scale_u8(void) { base_unroll_k_scale_u8(d8, a8, 181, N_U8); return 0; }
static uint64_t base_unroll_run_blend_u8(void) { base_unroll_k_blend_u8(d8, a8, b8, 77, N_U8); return 0; }
static uint64_t base_unroll_run_clamp_i32(void) { base_unroll_k_clamp_i32(d32, a32, -100000000, 100000000, N_I32); return 0; }
static uint64_t base_unroll_run_i32_to_f32(void) { base_unroll_k_i32_to_f32(df, a32, 0.5f, N_I32); return 0; }
static uint64_t base_unroll_run_fill_u32(void) { base_unroll_k_fill_u32(du32, 0xA5A5A5A5u, N_I32); return 0; }
static uint64_t base_unroll_run_copy_u8(void) { base_unroll_k_copy_u8(d8, a8, N_U8); return 0; }
static uint64_t base_unroll_run_stencil3_u8(void) { base_unroll_k_stencil3_u8(d8, a8, N_U8); return 0; }
static uint64_t base_unroll_run_rgb_to_gray(void) { base_unroll_k_rgb_to_gray(g8, rgb8, N_RGB); return 0; }
static uint64_t base_unroll_run_matmul_f32(void) { memset(mc, 0, N_MAT * N_MAT * sizeof(float)); base_unroll_k_matmul_f32(mc, ma, mb, N_MAT); return 0; }
static uint64_t base_unroll_run_dot_f32(void) { return bits_of_float(base_unroll_k_dot_f32(af, bf, N_I32)); }
static uint64_t base_unroll_run_prefix_sum_i32(void) { base_unroll_k_prefix_sum_i32(p32, N_I32); return 0; }
static uint64_t base_unroll_run_histogram_u8(void) { base_unroll_k_histogram_u8(hist, a8, N_U8); return 0; }
static uint64_t base_unroll_run_find_u8(void) { return base_unroll_k_find_u8(f8, N_U8, 250); }
static uint64_t base_unroll_run_crc32_table(void) { return base_unroll_k_crc32_table(a8, N_U8, crc_table); }
static uint64_t base_unroll_run_fnv1a(void) { return base_unroll_k_fnv1a(a8, N_U8); }

static const Kernel base_unroll[] =
{
    { "sum_i32", base_unroll_run_sum_i32, N_I32 },
    { "sum_u8", base_unroll_run_sum_u8, N_U8 },
    { "dot_i16", base_unroll_run_dot_i16, N_I16 },
    { "max_i32", base_unroll_run_max_i32, N_I32 },
    { "count_eq_u8", base_unroll_run_count_eq_u8, N_U8 },
    { "cond_sum_i32", base_unroll_run_cond_sum_i32, N_I32 },
    { "popcount_u64", base_unroll_run_popcount_u64, N_U64 },
    { "aos_sum", base_unroll_run_aos_sum, N_AOS },
    { "add_i32", base_unroll_run_add_i32, N_I32 },
    { "saxpy_f32", base_unroll_run_saxpy_f32, N_I32 },
    { "scale_u8", base_unroll_run_scale_u8, N_U8 },
    { "blend_u8", base_unroll_run_blend_u8, N_U8 },
    { "clamp_i32", base_unroll_run_clamp_i32, N_I32 },
    { "i32_to_f32", base_unroll_run_i32_to_f32, N_I32 },
    { "fill_u32", base_unroll_run_fill_u32, N_I32 },
    { "copy_u8", base_unroll_run_copy_u8, N_U8 },
    { "stencil3_u8", base_unroll_run_stencil3_u8, N_U8 - 2 },
    { "rgb_to_gray", base_unroll_run_rgb_to_gray, N_RGB },
    { "matmul_f32", base_unroll_run_matmul_f32, N_MAT * N_MAT * N_MAT },
    { "dot_f32", base_unroll_run_dot_f32, N_I32 },
    { "prefix_sum_i32", base_unroll_run_prefix_sum_i32, N_I32 - 1 },
    { "histogram_u8", base_unroll_run_histogram_u8, N_U8 },
    { "find_u8", base_unroll_run_find_u8, N_U8 },
    { "crc32_table", base_unroll_run_crc32_table, N_U8 },
    { "fnv1a", base_unroll_run_fnv1a, N_U8 },
};
int64_t head_unroll_k_sum_i32(const int32_t *a, size_t n);
uint32_t head_unroll_k_sum_u8(const uint8_t *a, size_t n);
uint32_t head_unroll_k_dot_i16(const int16_t *a, const int16_t *b, size_t n);
int32_t head_unroll_k_max_i32(const int32_t *a, size_t n);
size_t head_unroll_k_count_eq_u8(const uint8_t *a, size_t n, uint8_t v);
int64_t head_unroll_k_cond_sum_i32(const int32_t *a, size_t n, int32_t t);
uint64_t head_unroll_k_popcount_u64(const uint64_t *a, size_t n);
int64_t head_unroll_k_aos_sum(const Particle *p, size_t n);
void head_unroll_k_add_i32(int32_t *d, const int32_t *a, const int32_t *b, size_t n);
void head_unroll_k_saxpy_f32(float *y, const float *x, float k, size_t n);
void head_unroll_k_scale_u8(uint8_t *d, const uint8_t *s, unsigned k, size_t n);
void head_unroll_k_blend_u8(uint8_t *d, const uint8_t *a, const uint8_t *b, unsigned alpha, size_t n);
void head_unroll_k_clamp_i32(int32_t *d, const int32_t *a, int lo, int hi, int n);
void head_unroll_k_i32_to_f32(float *d, const int32_t *a, float k, size_t n);
void head_unroll_k_fill_u32(uint32_t *d, uint32_t v, size_t n);
void head_unroll_k_copy_u8(uint8_t *d, const uint8_t *s, size_t n);
void head_unroll_k_stencil3_u8(uint8_t *d, const uint8_t *s, size_t n);
void head_unroll_k_rgb_to_gray(uint8_t *g, const uint8_t *rgb, int n);
void head_unroll_k_matmul_f32(float *c, const float *a, const float *b, size_t n);
float head_unroll_k_dot_f32(const float *a, const float *b, size_t n);
void head_unroll_k_prefix_sum_i32(int32_t *a, size_t n);
void head_unroll_k_histogram_u8(uint32_t *h, const uint8_t *a, size_t n);
size_t head_unroll_k_find_u8(const uint8_t *a, size_t n, uint8_t v);
uint32_t head_unroll_k_crc32_table(const uint8_t *a, size_t n, const uint32_t *t);
uint32_t head_unroll_k_fnv1a(const uint8_t *a, size_t n);
static uint64_t head_unroll_run_sum_i32(void) { return (uint64_t)head_unroll_k_sum_i32(a32, N_I32); }
static uint64_t head_unroll_run_sum_u8(void) { return head_unroll_k_sum_u8(a8, N_U8); }
static uint64_t head_unroll_run_dot_i16(void) { return head_unroll_k_dot_i16(a16, b16, N_I16); }
static uint64_t head_unroll_run_max_i32(void) { return (uint64_t)(int64_t)head_unroll_k_max_i32(a32, N_I32); }
static uint64_t head_unroll_run_count_eq_u8(void) { return head_unroll_k_count_eq_u8(a8, N_U8, 77); }
static uint64_t head_unroll_run_cond_sum_i32(void) { return (uint64_t)head_unroll_k_cond_sum_i32(a32, N_I32, 12345); }
static uint64_t head_unroll_run_popcount_u64(void) { return head_unroll_k_popcount_u64(a64, N_U64); }
static uint64_t head_unroll_run_aos_sum(void) { return (uint64_t)head_unroll_k_aos_sum(aos, N_AOS); }
static uint64_t head_unroll_run_add_i32(void) { head_unroll_k_add_i32(d32, a32, b32, N_I32); return 0; }
static uint64_t head_unroll_run_saxpy_f32(void) { head_unroll_k_saxpy_f32(yf, af, 0.001f, N_I32); return 0; }
static uint64_t head_unroll_run_scale_u8(void) { head_unroll_k_scale_u8(d8, a8, 181, N_U8); return 0; }
static uint64_t head_unroll_run_blend_u8(void) { head_unroll_k_blend_u8(d8, a8, b8, 77, N_U8); return 0; }
static uint64_t head_unroll_run_clamp_i32(void) { head_unroll_k_clamp_i32(d32, a32, -100000000, 100000000, N_I32); return 0; }
static uint64_t head_unroll_run_i32_to_f32(void) { head_unroll_k_i32_to_f32(df, a32, 0.5f, N_I32); return 0; }
static uint64_t head_unroll_run_fill_u32(void) { head_unroll_k_fill_u32(du32, 0xA5A5A5A5u, N_I32); return 0; }
static uint64_t head_unroll_run_copy_u8(void) { head_unroll_k_copy_u8(d8, a8, N_U8); return 0; }
static uint64_t head_unroll_run_stencil3_u8(void) { head_unroll_k_stencil3_u8(d8, a8, N_U8); return 0; }
static uint64_t head_unroll_run_rgb_to_gray(void) { head_unroll_k_rgb_to_gray(g8, rgb8, N_RGB); return 0; }
static uint64_t head_unroll_run_matmul_f32(void) { memset(mc, 0, N_MAT * N_MAT * sizeof(float)); head_unroll_k_matmul_f32(mc, ma, mb, N_MAT); return 0; }
static uint64_t head_unroll_run_dot_f32(void) { return bits_of_float(head_unroll_k_dot_f32(af, bf, N_I32)); }
static uint64_t head_unroll_run_prefix_sum_i32(void) { head_unroll_k_prefix_sum_i32(p32, N_I32); return 0; }
static uint64_t head_unroll_run_histogram_u8(void) { head_unroll_k_histogram_u8(hist, a8, N_U8); return 0; }
static uint64_t head_unroll_run_find_u8(void) { return head_unroll_k_find_u8(f8, N_U8, 250); }
static uint64_t head_unroll_run_crc32_table(void) { return head_unroll_k_crc32_table(a8, N_U8, crc_table); }
static uint64_t head_unroll_run_fnv1a(void) { return head_unroll_k_fnv1a(a8, N_U8); }

static const Kernel head_unroll[] =
{
    { "sum_i32", head_unroll_run_sum_i32, N_I32 },
    { "sum_u8", head_unroll_run_sum_u8, N_U8 },
    { "dot_i16", head_unroll_run_dot_i16, N_I16 },
    { "max_i32", head_unroll_run_max_i32, N_I32 },
    { "count_eq_u8", head_unroll_run_count_eq_u8, N_U8 },
    { "cond_sum_i32", head_unroll_run_cond_sum_i32, N_I32 },
    { "popcount_u64", head_unroll_run_popcount_u64, N_U64 },
    { "aos_sum", head_unroll_run_aos_sum, N_AOS },
    { "add_i32", head_unroll_run_add_i32, N_I32 },
    { "saxpy_f32", head_unroll_run_saxpy_f32, N_I32 },
    { "scale_u8", head_unroll_run_scale_u8, N_U8 },
    { "blend_u8", head_unroll_run_blend_u8, N_U8 },
    { "clamp_i32", head_unroll_run_clamp_i32, N_I32 },
    { "i32_to_f32", head_unroll_run_i32_to_f32, N_I32 },
    { "fill_u32", head_unroll_run_fill_u32, N_I32 },
    { "copy_u8", head_unroll_run_copy_u8, N_U8 },
    { "stencil3_u8", head_unroll_run_stencil3_u8, N_U8 - 2 },
    { "rgb_to_gray", head_unroll_run_rgb_to_gray, N_RGB },
    { "matmul_f32", head_unroll_run_matmul_f32, N_MAT * N_MAT * N_MAT },
    { "dot_f32", head_unroll_run_dot_f32, N_I32 },
    { "prefix_sum_i32", head_unroll_run_prefix_sum_i32, N_I32 - 1 },
    { "histogram_u8", head_unroll_run_histogram_u8, N_U8 },
    { "find_u8", head_unroll_run_find_u8, N_U8 },
    { "crc32_table", head_unroll_run_crc32_table, N_U8 },
    { "fnv1a", head_unroll_run_fnv1a, N_U8 },
};


static uint64_t digest_all(uint64_t h)
{
    h = digest_bytes(h, d8, N_U8);
    h = digest_bytes(h, g8, N_RGB);
    h = digest_bytes(h, d32, N_I32 * sizeof(int32_t));
    h = digest_bytes(h, p32, N_I32 * sizeof(int32_t));
    h = digest_bytes(h, df, N_I32 * sizeof(float));
    h = digest_bytes(h, yf, N_I32 * sizeof(float));
    h = digest_bytes(h, du32, N_I32 * sizeof(uint32_t));
    h = digest_bytes(h, mc, N_MAT * N_MAT * sizeof(float));
    h = digest_bytes(h, hist, sizeof(hist));
    return h;
}

static double now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

static double time_reps(const Kernel *k, uint64_t reps)
{
    double start = now();
    for (uint64_t r = 0; r < reps; r += 1)
    {
        k->run();
    }
    return now() - start;
}

// #2829: run the frozen 25-kernel corpus in one process and read counters around each timed body.
#include <linux/perf_event.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <unistd.h>
static int suite_counter(uint64_t event, int group)
{
    struct perf_event_attr attr = { .type = PERF_TYPE_HARDWARE, .size = sizeof(attr), .config = event,
        .disabled = group == -1, .pinned = group == -1, .exclude_kernel = 1, .exclude_hv = 1,
        .read_format = PERF_FORMAT_GROUP | PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING };
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, group, 0);
}
int main(int argc, char **argv)
{

    a8 = buffer(N_U8); b8 = buffer(N_U8); d8 = buffer(N_U8); f8 = buffer(N_U8);
    rgb8 = buffer(3 * N_RGB); g8 = buffer(N_RGB);
    a16 = buffer(BYTES); b16 = buffer(BYTES);
    a32 = buffer(BYTES); b32 = buffer(BYTES); d32 = buffer(BYTES); p32 = buffer(BYTES);
    a64 = buffer(BYTES); du32 = buffer(BYTES);
    af = buffer(BYTES); bf = buffer(BYTES); df = buffer(BYTES); yf = buffer(BYTES);
    ma = buffer(N_MAT * N_MAT * sizeof(float)); mb = buffer(N_MAT * N_MAT * sizeof(float)); mc = buffer(N_MAT * N_MAT * sizeof(float));
    aos = buffer(N_AOS * sizeof(Particle));

    if (argc != 2) return 1;
    const int timed = strcmp(argv[1],"verify")!=0;
    const int pad = timed ? atoi(argv[1]) : 0;
    const Kernel *sets[]={base_default,head_default,base_unroll,head_unroll};
    const char *labels[]={"base-default","head-default","base-unroll","head-unroll"};
    int leader=timed ? suite_counter(PERF_COUNT_HW_CPU_CYCLES,-1) : -1;
    int member=timed ? suite_counter(PERF_COUNT_HW_INSTRUCTIONS,leader) : -1;
    if(timed && (leader<0||member<0)) return 2;
    for (unsigned i=0;i<25;++i) {
        for(unsigned round=0;round<(timed ? 5u : 1u);++round) {
            for(unsigned j=0;j<4;++j) {
                unsigned v=(j+i+round+pad/16)%4;
                if(round%2) v=3-v;
                const Kernel *k=&sets[v][i];
                initialize();
        uint64_t h = 0xcbf29ce484222325ull;
        for (unsigned j = 0; j < 3; j++) {
            uint64_t v = k->run();
            h = digest_bytes(h, &v, sizeof(v));
        }
        h = digest_all(h);
        uint64_t reps = 16384;
        if (strcmp(k->name,"saxpy_f32") == 0 || strcmp(k->name,"i32_to_f32") == 0 || strcmp(k->name,"dot_f32") == 0) reps=65536;
        if (strcmp(k->name,"matmul_f32") == 0) reps=256;
        uint64_t group[5]={0};
        double seconds=0;
        if (timed) {
            initialize();
            if (ioctl(leader, PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP) < 0 ||
                ioctl(leader, PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP) < 0) return 3;
            seconds=time_reps(k,reps);
            if (ioctl(leader, PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP) < 0 ||
                read(leader,group,sizeof(group)) != sizeof(group) || group[0] != 2 ||
                group[1] == 0 || group[1] != group[2] || group[3] == 0 || group[4] == 0) return 4;
        }

                printf("%s %u %s %zu %llu %.9f %llu %llu %016llx\n", labels[v],round,k->name,k->elements,(unsigned long long)reps,seconds,(unsigned long long)group[3],(unsigned long long)group[4],(unsigned long long)h);
            }
        }
    }
    if(timed) { close(member); close(leader); }
    return 0;
}
