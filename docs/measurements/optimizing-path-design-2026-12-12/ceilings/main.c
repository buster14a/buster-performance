// Second set of ceilings for buster#4964's redesign: plain.c's loops against hand.c's AVX-512 forms, in user cycles
// on one pinned core. Every pair is checked to give the same bytes before it is timed. Sections: crc, matmul,
// reductions, compact, tables (one as the argument, or all).
#define _GNU_SOURCE
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

void plain_matmul_f32(size_t n, const float* restrict a, const float* restrict b, float* restrict c);
void plain_matmul_f32_nofma(size_t n, const float* restrict a, const float* restrict b, float* restrict c);
void plain_matmul_f64(size_t n, const double* restrict a, const double* restrict b, double* restrict c);
void plain_matvec_f32(size_t n, const float* restrict a, const float* restrict x, float* restrict y);
void plain_fir_f32(float* restrict y, const float* restrict x, const float* restrict h, size_t outputs, size_t taps);
uint32_t plain_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n);
size_t plain_compact_u8(uint8_t* restrict out, const uint8_t* restrict in, size_t n, uint8_t t);
size_t plain_compact_u64(uint64_t* restrict out, const uint64_t* restrict in, size_t n, uint64_t t);
void plain_lut64(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n);
void plain_lut256(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n);
void hand_matmul_f32(size_t n, const float* restrict a, const float* restrict b, float* restrict c, size_t block);
void hand_matmul_f32_nofma(size_t n, const float* restrict a, const float* restrict b, float* restrict c, size_t block);
void hand_matmul_f64(size_t n, const double* restrict a, const double* restrict b, double* restrict c, size_t block);
void hand_matvec_f32(size_t n, const float* restrict a, const float* restrict x, float* restrict y);
void hand_fir_f32(float* restrict y, const float* restrict x, const float* restrict h, size_t outputs, size_t taps);
int hand_crc_constants_ok(void);
uint32_t hand_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n);
size_t hand_compact_u8(uint8_t* restrict out, const uint8_t* restrict in, size_t n, uint8_t t);
size_t hand_compact_u64(uint64_t* restrict out, const uint64_t* restrict in, size_t n, uint64_t t);
void hand_lut64(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n);
void hand_lut256(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n);

static int fd_cycles = -1;
static bool use_tsc = false;
typedef struct Reading Reading;
struct Reading
{
    uint64_t value;
    uint64_t enabled;
    uint64_t running;
};

static Reading perf_read(void)
{
    Reading reading = { 0, 0, 0 };
    if (fd_cycles >= 0 && read(fd_cycles, &reading, sizeof(reading)) != (ssize_t)sizeof(reading))
    {
        reading.value = 0;
    }
    return reading;
}

static uint64_t cycles_now(void)
{
    return use_tsc ? __rdtsc() : perf_read().value;
}

static uint64_t rng_state = UINT64_C(0x9E3779B97F4A7C15);
static uint64_t rng(void)
{
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rng_state = x;
    return x * UINT64_C(0x2545F4914F6CDD1D);
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

static void* pages(size_t bytes)
{
    const size_t rounded = (bytes + 4095u) & ~(size_t)4095u;
    void* p = aligned_alloc(4096, rounded);
    if (p == NULL)
    {
        exit(1);
    }
    memset(p, 0, rounded);
    return p;
}

static void fail(const char* what)
{
    fprintf(stderr, "MISMATCH: %s\n", what);
    exit(1);
}

static void fill_bytes(void* p, size_t bytes)
{
    uint8_t* q = p;
    for (size_t i = 0; i < bytes; i += 1)
    {
        q[i] = (uint8_t)(rng() >> 56);
    }
}

static uint64_t samples[128];
// One timed region a repetition; SETUP runs outside it. The median is kept.
#define TIMED(reps, SETUP, RUN, out) \
    do \
    { \
        for (unsigned rep_ = 0; rep_ < (reps); rep_ += 1) \
        { \
            SETUP; \
            const uint64_t c0_ = cycles_now(); \
            RUN; \
            samples[rep_] = cycles_now() - c0_; \
        } \
        qsort(samples, (reps), sizeof(uint64_t), compare_u64); \
        (out) = (double)samples[(reps) / 2]; \
    } while (0)

static volatile uint64_t sink;

static void bench_crc(void)
{
    uint32_t table[256];
    for (uint32_t i = 0; i < 256; i += 1)
    {
        uint32_t x = i;
        for (int bit = 0; bit < 8; bit += 1)
        {
            x = (x >> 1) ^ (0xEDB88320u & (0u - (x & 1u)));
        }
        table[i] = x;
    }
    if (hand_crc_constants_ok() == 0)
    {
        fail("crc fold constants");
    }
    uint8_t* p = pages(1 << 17);
    fill_bytes(p, 1 << 17);
    for (size_t n = 0; n <= 1200; n += 1)
    {
        const uint32_t start = (uint32_t)rng();
        if (plain_crc(table, start, p + (n & 7), n) != hand_crc(table, start, p + (n & 7), n))
        {
            fail("crc");
        }
    }
    if (plain_crc(table, 0xFFFFFFFFu, p, 100000) != hand_crc(table, 0xFFFFFFFFu, p, 100000))
    {
        fail("crc long");
    }
    printf("\n## Table CRC-32, raw state (checked equal at every length from 0 to 1,200 and at 100,000)\n\n");
    printf("| bytes | plain loop, cycles/byte | carry-less folds, cycles/byte | plain / folded |\n| ---: | ---: | ---: | ---: |\n");
    static const size_t sizes[] = { 16, 64, 256, 1024, 4096, 65536 };
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
    {
        const size_t n = sizes[s];
        const unsigned calls = n >= 65536 ? 4 : n >= 4096 ? 40 : 400;
        double base;
        double best;
        uint32_t crc = 1;
        TIMED(31, (void)0, for (unsigned call = 0; call < calls; call += 1) { crc = plain_crc(table, crc, p, n); } sink = crc, base);
        TIMED(31, (void)0, for (unsigned call = 0; call < calls; call += 1) { crc = hand_crc(table, crc, p, n); } sink = crc, best);
        printf("| %zu | %.3f | %.4f | %.1f |\n", n, base / ((double)n * calls), best / ((double)n * calls), base / best);
    }
    free(p);
}

typedef void (*PlainProduct)(size_t, const float* restrict, const float* restrict, float* restrict);
typedef void (*HandProduct)(size_t, const float* restrict, const float* restrict, float* restrict, size_t);

static void product_rows(const char* name, PlainProduct plain, HandProduct hand, const size_t* sizes, size_t size_count)
{
    for (size_t s = 0; s < size_count; s += 1)
    {
        const size_t n = sizes[s];
        const unsigned reps = n <= 200 ? 21 : n <= 500 ? 5 : 3;
        const size_t bytes = n * n * sizeof(float);
        float* a = pages(bytes);
        float* b = pages(bytes);
        float* c0 = pages(bytes);
        float* c1 = pages(bytes);
        for (size_t i = 0; i < n * n; i += 1)
        {
            a[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
            b[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
        }
        const double flops = 2.0 * (double)n * (double)n * (double)n;
        double base;
        TIMED(reps, (void)0, plain(n, a, b, c0), base);
        printf("| %s | %zu | plain i-j-k | %.1f | %.2f | 1.0 | |\n", name, n, base / 1e6, flops / base);
        const size_t blocks[3] = { 64, 128, n };
        for (size_t k = n <= 200 ? 2 : 0; k < 3; k += 1)
        {
            double cycles;
            memset(c1, 0xFF, bytes);
            TIMED(reps, (void)0, hand(n, a, b, c1, blocks[k]), cycles);
            printf("| %s | %zu | 6 by 32 chains, k in blocks of %zu | %.1f | %.2f | %.1f | %s |\n", name, n, blocks[k], cycles / 1e6, flops / cycles, base / cycles, memcmp(c0, c1, bytes) == 0 ? "yes" : "NO");
        }
        free(a);
        free(b);
        free(c0);
        free(c1);
    }
}

static void bench_matmul(void)
{
    printf("\n## Matrix product with no allocation (peak with fused multiply-add: 64 flops/cycle)\n\n");
    printf("| kind | n | form | M cycles | flops/cycle | plain / this | bits equal |\n| --- | ---: | --- | ---: | ---: | ---: | --- |\n");
    static const size_t fused_sizes[] = { 96, 100, 480, 500, 960, 1000 };
    product_rows("float, fused", plain_matmul_f32, hand_matmul_f32, fused_sizes, 6);
    static const size_t other_sizes[] = { 480, 960 };
    product_rows("float, contraction off", plain_matmul_f32_nofma, hand_matmul_f32_nofma, other_sizes, 2);
    for (size_t s = 0; s < 2; s += 1)
    {
        const size_t n = other_sizes[s];
        const unsigned reps = n <= 500 ? 5 : 3;
        const size_t bytes = n * n * sizeof(double);
        double* a = pages(bytes);
        double* b = pages(bytes);
        double* c0 = pages(bytes);
        double* c1 = pages(bytes);
        for (size_t i = 0; i < n * n; i += 1)
        {
            a[i] = (double)((int64_t)(rng() >> 11) - (INT64_C(1) << 52)) / 4503599627370496.0;
            b[i] = (double)((int64_t)(rng() >> 11) - (INT64_C(1) << 52)) / 4503599627370496.0;
        }
        const double flops = 2.0 * (double)n * (double)n * (double)n;
        double base;
        double cycles;
        TIMED(reps, (void)0, plain_matmul_f64(n, a, b, c0), base);
        printf("| double, fused | %zu | plain i-j-k | %.1f | %.2f | 1.0 | |\n", n, base / 1e6, flops / base);
        TIMED(reps, (void)0, hand_matmul_f64(n, a, b, c1, 128), cycles);
        printf("| double, fused | %zu | 6 by 16 chains, k in blocks of 128 | %.1f | %.2f | %.1f | %s |\n", n, cycles / 1e6, flops / cycles, base / cycles, memcmp(c0, c1, bytes) == 0 ? "yes" : "NO");
        free(a);
        free(b);
        free(c0);
        free(c1);
    }
}

static void bench_reductions(void)
{
    printf("\n## Other strict sums\n\n");
    printf("| loop | size | plain, flops/cycle | hand, flops/cycle | plain / hand | bits equal |\n| --- | --- | ---: | ---: | ---: | --- |\n");
    static const size_t sizes[] = { 480, 960 };
    for (size_t s = 0; s < 2; s += 1)
    {
        const size_t n = sizes[s];
        float* a = pages(n * n * sizeof(float));
        float* x = pages(n * sizeof(float));
        float* y0 = pages(n * sizeof(float));
        float* y1 = pages(n * sizeof(float));
        for (size_t i = 0; i < n * n; i += 1)
        {
            a[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
        }
        for (size_t i = 0; i < n; i += 1)
        {
            x[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
        }
        const double flops = 2.0 * (double)n * (double)n;
        double base;
        double cycles;
        TIMED(31, (void)0, plain_matvec_f32(n, a, x, y0), base);
        TIMED(31, (void)0, hand_matvec_f32(n, a, x, y1), cycles);
        printf("| matrix times vector, eight scalar chains | n = %zu | %.2f | %.2f | %.1f | %s |\n", n, flops / base, flops / cycles, base / cycles, memcmp(y0, y1, n * sizeof(float)) == 0 ? "yes" : "NO");
        free(a);
        free(x);
        free(y0);
        free(y1);
    }
    static const size_t taps[] = { 16, 64, 256 };
    for (size_t t = 0; t < 3; t += 1)
    {
        const size_t outputs = 4096;
        float* x = pages((outputs + taps[t]) * sizeof(float));
        float* h = pages(taps[t] * sizeof(float));
        float* y0 = pages(outputs * sizeof(float));
        float* y1 = pages(outputs * sizeof(float));
        for (size_t i = 0; i < outputs + taps[t]; i += 1)
        {
            x[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
        }
        for (size_t i = 0; i < taps[t]; i += 1)
        {
            h[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 8388608.0f;
        }
        const double flops = 2.0 * (double)outputs * (double)taps[t];
        double base;
        double cycles;
        TIMED(31, (void)0, plain_fir_f32(y0, x, h, outputs, taps[t]), base);
        TIMED(31, (void)0, hand_fir_f32(y1, x, h, outputs, taps[t]), cycles);
        printf("| FIR filter, 128 outputs at once | %zu taps, 4,096 outputs | %.2f | %.2f | %.1f | %s |\n", taps[t], flops / base, flops / cycles, base / cycles, memcmp(y0, y1, outputs * sizeof(float)) == 0 ? "yes" : "NO");
        free(x);
        free(h);
        free(y0);
        free(y1);
    }
}

static void bench_compact(void)
{
    enum { N = 65536 };
    uint8_t* in8 = pages(N);
    uint8_t* out8 = pages(N + 64);
    uint8_t* ref8 = pages(N + 64);
    uint64_t* in64 = pages(N * 8);
    uint64_t* out64 = pages((N + 8) * 8);
    uint64_t* ref64 = pages((N + 8) * 8);
    printf("\n## Compaction of %d elements, fresh random data a repetition\n\n", N);
    printf("| element | kept | plain loop, cycles/element | compress and masked store | plain / this |\n| --- | ---: | ---: | ---: | ---: |\n");
    static const double rates[] = { 0.50, 0.10, 0.01 };
    for (size_t r = 0; r < 3; r += 1)
    {
        const uint8_t t8 = (uint8_t)(rates[r] * 256.0);
        fill_bytes(in8, N);
        const size_t k = plain_compact_u8(ref8, in8, N, t8);
        if (hand_compact_u8(out8, in8, N, t8) != k || memcmp(out8, ref8, k) != 0)
        {
            fail("compact u8");
        }
        double base;
        double cycles;
        TIMED(51, fill_bytes(in8, N), sink = plain_compact_u8(out8, in8, N, t8), base);
        TIMED(51, fill_bytes(in8, N), sink = hand_compact_u8(out8, in8, N, t8), cycles);
        printf("| uint8 | %.0f%% | %.2f | %.3f | %.1f |\n", rates[r] * 100.0, base / N, cycles / N, base / cycles);
    }
    for (size_t r = 0; r < 3; r += 1)
    {
        const uint64_t t64 = (uint64_t)(rates[r] * 18446744073709551616.0);
        fill_bytes(in64, N * 8);
        const size_t k = plain_compact_u64(ref64, in64, N, t64);
        if (hand_compact_u64(out64, in64, N, t64) != k || memcmp(out64, ref64, k * 8) != 0)
        {
            fail("compact u64");
        }
        double base;
        double cycles;
        TIMED(31, fill_bytes(in64, N * 8), sink = plain_compact_u64(out64, in64, N, t64), base);
        TIMED(31, fill_bytes(in64, N * 8), sink = hand_compact_u64(out64, in64, N, t64), cycles);
        printf("| uint64 | %.0f%% | %.2f | %.3f | %.1f |\n", rates[r] * 100.0, base / N, cycles / N, base / cycles);
    }
}

static void bench_tables(void)
{
    enum { N = 4096, CALLS = 200 };
    uint8_t* in = pages(N);
    uint8_t* out0 = pages(N);
    uint8_t* out1 = pages(N);
    uint8_t table[256];
    fill_bytes(in, N);
    fill_bytes(table, 256);
    printf("\n## Byte tables over %d bytes\n\n", N);
    printf("| table | plain loop, cycles/byte | in registers, cycles/byte | plain / this |\n| --- | ---: | ---: | ---: |\n");
    double base;
    double cycles;
    plain_lut64(out0, in, table, N);
    hand_lut64(out1, in, table, N);
    if (memcmp(out0, out1, N) != 0)
    {
        fail("lut64");
    }
    TIMED(51, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { plain_lut64(out0, in, table, N); }, base);
    TIMED(51, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { hand_lut64(out1, in, table, N); }, cycles);
    printf("| 64 entries, one byte permute | %.3f | %.4f | %.1f |\n", base / ((double)N * CALLS), cycles / ((double)N * CALLS), base / cycles);
    plain_lut256(out0, in, table, N);
    hand_lut256(out1, in, table, N);
    if (memcmp(out0, out1, N) != 0)
    {
        fail("lut256");
    }
    TIMED(51, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { plain_lut256(out0, in, table, N); }, base);
    TIMED(51, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { hand_lut256(out1, in, table, N); }, cycles);
    printf("| 256 entries, two permutes and a blend | %.3f | %.4f | %.1f |\n", base / ((double)N * CALLS), cycles / ((double)N * CALLS), base / cycles);
}

int main(int argc, char** argv)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    fd_cycles = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    if (fd_cycles < 0)
    {
        use_tsc = true;
        printf("perf_event_open failed: cycles below are TSC ticks\n");
    }
    printf("compiler: %s\n", __VERSION__);
    const char* only = argc > 1 ? argv[1] : "";
#define WANT(name) (only[0] == 0 || strcmp(only, name) == 0)
    if (WANT("crc")) bench_crc();
    if (WANT("matmul")) bench_matmul();
    if (WANT("reductions")) bench_reductions();
    if (WANT("compact")) bench_compact();
    if (WANT("tables")) bench_tables();
    if (!use_tsc)
    {
        const Reading cycles = perf_read();
        printf("\ncounter ran %.2f%% of the time it was enabled\n", 100.0 * (double)cycles.running / (double)cycles.enabled);
    }
    return 0;
}
