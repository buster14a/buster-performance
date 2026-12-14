// Ceilings for the loops buster#4964 names: each plain loop of naive.c against its hand-written AVX-512 form in
// best.c, in user cycles on one pinned core. Every pair is checked to give the same bytes before it is timed.
//
//   clang -O3 -march=znver5 -c naive.c best.c && clang -O2 -march=znver5 main.c naive.o best.o -o ceilings
//   taskset -c 2 ./ceilings
#define _GNU_SOURCE
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

size_t naive_compact(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t naive_compact_branchless(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t best_compact_masked(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t best_compact_fullstore(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t);
size_t naive_find(const uint8_t* p, size_t n, uint8_t c);
size_t best_find(const uint8_t* p, size_t n, uint8_t c);
size_t best_find_x4(const uint8_t* p, size_t n, uint8_t c);
void naive_prefix_u32(uint32_t* a, size_t n);
void best_prefix_u32(uint32_t* a, size_t n);
void naive_prefix_u8(uint8_t* a, size_t n);
void best_prefix_u8(uint8_t* a, size_t n);
void naive_hist(uint32_t* restrict h, const uint8_t* restrict p, size_t n);
void best_hist(uint32_t* restrict h, const uint8_t* restrict p, size_t n);
void naive_lut16(uint8_t* restrict out, const uint8_t* restrict in, size_t n);
void best_lut16(uint8_t* restrict out, const uint8_t* restrict in, size_t n);
void naive_bitrev8(uint8_t* restrict out, const uint8_t* restrict in, size_t n);
uint32_t naive_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n);
void naive_matmul_ijk(size_t n, const float* restrict a, const float* restrict b, float* restrict c);
void naive_matmul_ikj(size_t n, const float* restrict a, const float* restrict b, float* restrict c);
void best_matmul(size_t n, const float* restrict a, const float* restrict b, float* restrict c, float* restrict pack_a, float* restrict pack_b);
void naive_sort16(uint32_t* a);
void best_sort16(uint32_t* a);

static int fd_cycles = -1;
static int fd_misses = -1;
static bool use_tsc = false;

static int perf_open(uint64_t config)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = config;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    attr.read_format = PERF_FORMAT_TOTAL_TIME_ENABLED | PERF_FORMAT_TOTAL_TIME_RUNNING;
    return (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
}

typedef struct Reading Reading;
struct Reading
{
    uint64_t value;
    uint64_t enabled;
    uint64_t running;
};

static Reading perf_read(int fd)
{
    Reading reading = { 0, 0, 0 };
    if (fd >= 0 && read(fd, &reading, sizeof(reading)) != (ssize_t)sizeof(reading))
    {
        reading.value = 0;
    }
    return reading;
}

static uint64_t cycles_now(void)
{
    return use_tsc ? __rdtsc() : perf_read(fd_cycles).value;
}

static uint64_t misses_now(void)
{
    return use_tsc ? 0 : perf_read(fd_misses).value;
}

static double seconds_now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + 1e-9 * (double)ts.tv_nsec;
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

static uint64_t median(uint64_t* values, size_t count)
{
    qsort(values, count, sizeof(uint64_t), compare_u64);
    return values[count / 2];
}

static void* pages(size_t bytes)
{
    const size_t rounded = (bytes + 4095u) & ~(size_t)4095u;
    void* p = aligned_alloc(4096, rounded);
    if (p == NULL)
    {
        fprintf(stderr, "out of memory\n");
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

#define REPS_MAX 401
static uint64_t sample_cycles[REPS_MAX];
static uint64_t sample_misses[REPS_MAX];
static volatile size_t sink;

// One timed region per repetition: SETUP runs outside it, RUN inside. The median of the repetitions is kept.
#define TIMED(reps, SETUP, RUN, out_cycles, out_misses) \
    do \
    { \
        for (unsigned rep_ = 0; rep_ < (reps); rep_ += 1) \
        { \
            SETUP; \
            const uint64_t m0_ = misses_now(); \
            const uint64_t c0_ = cycles_now(); \
            RUN; \
            const uint64_t c1_ = cycles_now(); \
            const uint64_t m1_ = misses_now(); \
            sample_cycles[rep_] = c1_ - c0_; \
            sample_misses[rep_] = m1_ - m0_; \
        } \
        (out_cycles) = (double)median(sample_cycles, (reps)); \
        (out_misses) = (double)median(sample_misses, (reps)); \
    } while (0)

// ---------------------------------------------------------------------------------------------------------------
typedef size_t (*CompactFunction)(uint32_t* restrict, const uint32_t* restrict, size_t, uint32_t);

static void fill_random_u32(uint32_t* a, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        a[i] = (uint32_t)(rng() >> 32);
    }
}

static void bench_compact(void)
{
    enum { N = 65536, REPS = 101 };
    uint32_t* in = pages(N * 4);
    uint32_t* out = pages((N + 64) * 4);
    uint32_t* reference = pages((N + 64) * 4);
    static const struct { const char* name; CompactFunction function; } functions[] = {
        { "clang, plain loop", naive_compact },
        { "clang, branchless source", naive_compact_branchless },
        { "AVX-512, masked store", best_compact_masked },
        { "AVX-512, whole store", best_compact_fullstore },
    };
    static const double rates[] = { 0.50, 0.10, 0.90, 0.01, 0.99 };
    printf("\n## Stream compaction: `if (in[i] < t) out[k++] = in[i]`, %d uint32 (L2), fresh random data a repetition\n\n", N);
    printf("| kept | form | cycles/element | mispredicts/element | plain loop / this |\n| ---: | --- | ---: | ---: | ---: |\n");
    for (size_t r = 0; r < sizeof(rates) / sizeof(rates[0]); r += 1)
    {
        const uint32_t t = (uint32_t)(rates[r] * 4294967296.0);
        double base = 0.0;
        for (size_t f = 0; f < sizeof(functions) / sizeof(functions[0]); f += 1)
        {
            rng_state = UINT64_C(0x1234567) + r;
            fill_random_u32(in, N);
            const size_t k_reference = naive_compact(reference, in, N, t);
            const size_t k = functions[f].function(out, in, N, t);
            if (k != k_reference || memcmp(out, reference, k * 4) != 0)
            {
                fail(functions[f].name);
            }
            double cycles;
            double misses;
            TIMED(REPS, fill_random_u32(in, N), sink = functions[f].function(out, in, N, t), cycles, misses);
            if (f == 0)
            {
                base = cycles;
            }
            printf("| %.0f%% | %s | %.2f | %.3f | %.1f |\n", rates[r] * 100.0, functions[f].name, cycles / N, misses / N, base / cycles);
        }
    }
    free(in);
    free(out);
    free(reference);
}

// ---------------------------------------------------------------------------------------------------------------
typedef size_t (*FindFunction)(const uint8_t*, size_t, uint8_t);

static size_t libc_find(const uint8_t* p, size_t n, uint8_t c)
{
    const uint8_t* hit = memchr(p, c, n);
    return hit != NULL ? (size_t)(hit - p) : n;
}

static void bench_find(void)
{
    enum { BYTES = 16384, CALLS = 2000, REPS = 51 };
    uint8_t* buffer = pages(BYTES + 4096);
    static const struct { const char* name; FindFunction function; } functions[] = {
        { "clang, plain loop", naive_find },
        { "AVX-512, aligned 64-byte blocks", best_find },
        { "AVX-512, four blocks a branch", best_find_x4 },
        { "glibc memchr", libc_find },
    };
    static const size_t hits[] = { 7, 15, 31, 63, 127, 255, 1023, 4095 };
    printf("\n## Early exit: first byte equal to c through a pointer of unknown extent (the bytes start 21 past a 64-byte boundary)\n\n");
    printf("| hit at index | form | cycles/call | plain loop / this |\n| ---: | --- | ---: | ---: |\n");
    uint8_t* p = buffer + 21;
    for (size_t h = 0; h < sizeof(hits) / sizeof(hits[0]); h += 1)
    {
        memset(buffer, 'a', BYTES);
        p[hits[h]] = 'z';
        double base = 0.0;
        for (size_t f = 0; f < sizeof(functions) / sizeof(functions[0]); f += 1)
        {
            if (functions[f].function(p, BYTES - 64, 'z') != hits[h] || functions[f].function(p, hits[h], 'z') != hits[h] || functions[f].function(p, 3, 'z') != 3)
            {
                fail(functions[f].name);
            }
            double cycles;
            double misses;
            size_t total = 0;
            TIMED(REPS, total = 0, for (unsigned call = 0; call < CALLS; call += 1) { total += functions[f].function(p, BYTES - 64, 'z'); } sink = total, cycles, misses);
            (void)misses;
            if (f == 0)
            {
                base = cycles;
            }
            printf("| %zu | %s | %.1f | %.1f |\n", hits[h], functions[f].name, cycles / CALLS, base / cycles);
        }
    }
    free(buffer);
}

// ---------------------------------------------------------------------------------------------------------------
static void bench_prefix(void)
{
    enum { REPS = 51 };
    static const size_t sizes[] = { 4096, 1u << 20 };
    printf("\n## Prefix sum in place: `a[i] += a[i - 1]`\n\n");
    printf("| elements | type | form | cycles/element | plain loop / this |\n| ---: | --- | --- | ---: | ---: |\n");
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
    {
        const size_t n = sizes[s];
        const unsigned calls = n <= 4096 ? 200 : 2;
        uint32_t* a = pages(n * 4);
        uint32_t* b = pages(n * 4);
        fill_random_u32(a, n);
        memcpy(b, a, n * 4);
        naive_prefix_u32(a, n);
        best_prefix_u32(b, n);
        if (memcmp(a, b, n * 4) != 0)
        {
            fail("prefix u32");
        }
        double base;
        double cycles;
        double misses;
        TIMED(REPS, (void)0, for (unsigned call = 0; call < calls; call += 1) { naive_prefix_u32(a, n); }, base, misses);
        printf("| %zu | uint32 | clang, plain loop | %.2f | 1.0 |\n", n, base / ((double)n * calls));
        TIMED(REPS, (void)0, for (unsigned call = 0; call < calls; call += 1) { best_prefix_u32(a, n); }, cycles, misses);
        printf("| %zu | uint32 | AVX-512, four steps of 16 lanes | %.2f | %.1f |\n", n, cycles / ((double)n * calls), base / cycles);
        uint8_t* c = (uint8_t*)a;
        uint8_t* d = (uint8_t*)b;
        fill_random_u32(a, n / 4);
        memcpy(d, c, n);
        naive_prefix_u8(c, n);
        best_prefix_u8(d, n);
        if (memcmp(c, d, n) != 0)
        {
            fail("prefix u8");
        }
        TIMED(REPS, (void)0, for (unsigned call = 0; call < calls; call += 1) { naive_prefix_u8(c, n); }, base, misses);
        printf("| %zu | uint8 | clang, plain loop | %.2f | 1.0 |\n", n, base / ((double)n * calls));
        TIMED(REPS, (void)0, for (unsigned call = 0; call < calls; call += 1) { best_prefix_u8(c, n); }, cycles, misses);
        printf("| %zu | uint8 | AVX-512, six steps of 64 lanes | %.2f | %.1f |\n", n, cycles / ((double)n * calls), base / cycles);
        (void)misses;
        free(a);
        free(b);
    }
}

// ---------------------------------------------------------------------------------------------------------------
static void bench_hist(void)
{
    enum { N = 65536, CALLS = 20, REPS = 51 };
    uint8_t* p = pages(N);
    uint32_t h1[256];
    uint32_t h2[256];
    printf("\n## Histogram of %d bytes: `h[p[i]] += 1`\n\n", N);
    printf("| bytes | form | cycles/byte | plain loop / this |\n| --- | --- | ---: | ---: |\n");
    for (unsigned kind = 0; kind < 3; kind += 1)
    {
        const char* name = kind == 0 ? "uniform random" : kind == 1 ? "all equal" : "runs of 1 to 8 equal bytes";
        if (kind == 0)
        {
            fill_random_u32((uint32_t*)p, N / 4);
        }
        else if (kind == 1)
        {
            memset(p, 'e', N);
        }
        else
        {
            size_t i = 0;
            while (i < N)
            {
                const uint64_t x = rng();
                const size_t run = 1 + (size_t)((x >> 8) & 7);
                for (size_t j = 0; j < run && i < N; j += 1)
                {
                    p[i++] = (uint8_t)x;
                }
            }
        }
        memset(h1, 0, sizeof(h1));
        memset(h2, 0, sizeof(h2));
        naive_hist(h1, p, N);
        best_hist(h2, p, N);
        if (memcmp(h1, h2, sizeof(h1)) != 0)
        {
            fail("histogram");
        }
        double base;
        double cycles;
        double misses;
        TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { naive_hist(h1, p, N); }, base, misses);
        printf("| %s | clang, plain loop | %.2f | 1.0 |\n", name, base / ((double)N * CALLS));
        TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { best_hist(h2, p, N); }, cycles, misses);
        printf("| %s | four private tables | %.2f | %.1f |\n", name, cycles / ((double)N * CALLS), base / cycles);
        (void)misses;
    }
    free(p);
}

// ---------------------------------------------------------------------------------------------------------------
static void best_bitrev8(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
{
    const __m512i matrix = _mm512_set1_epi64((long long)UINT64_C(0x8040201008040201));
    for (size_t i = 0; i + 64 <= n; i += 64)
    {
        _mm512_storeu_si512(out + i, _mm512_gf2p8affine_epi64_epi8(_mm512_loadu_si512(in + i), matrix, 0));
    }
}

static void bench_bytes(void)
{
    enum { N = 4096, CALLS = 500, REPS = 51 };
    uint8_t* in = pages(N);
    uint8_t* out1 = pages(N);
    uint8_t* out2 = pages(N);
    fill_random_u32((uint32_t*)in, N / 4);
    double base;
    double cycles;
    double misses;
    printf("\n## Byte maps over %d bytes (L1)\n\n", N);
    printf("| loop | form | cycles/byte | plain loop / this |\n| --- | --- | ---: | ---: |\n");
    naive_lut16(out1, in, N);
    best_lut16(out2, in, N);
    if (memcmp(out1, out2, N) != 0)
    {
        fail("lut16");
    }
    TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { naive_lut16(out1, in, N); }, base, misses);
    printf("| 16-entry table, `out[i] = t[in[i] & 15]` | clang, plain loop | %.3f | 1.0 |\n", base / ((double)N * CALLS));
    TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { best_lut16(out2, in, N); }, cycles, misses);
    printf("| 16-entry table | AVX-512 vpshufb | %.3f | %.1f |\n", cycles / ((double)N * CALLS), base / cycles);
    naive_bitrev8(out1, in, N);
    best_bitrev8(out2, in, N);
    if (memcmp(out1, out2, N) != 0)
    {
        fail("bitrev8");
    }
    TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { naive_bitrev8(out1, in, N); }, base, misses);
    printf("| bit reversal of each byte, three swaps | clang, plain loop | %.3f | 1.0 |\n", base / ((double)N * CALLS));
    TIMED(REPS, (void)0, for (unsigned call = 0; call < CALLS; call += 1) { best_bitrev8(out2, in, N); }, cycles, misses);
    printf("| bit reversal of each byte | AVX-512 vgf2p8affineqb by hand | %.3f | %.1f |\n", cycles / ((double)N * CALLS), base / cycles);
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
    uint32_t crc = 0;
    TIMED(REPS, (void)0, for (unsigned call = 0; call < 50; call += 1) { crc = naive_crc(table, crc, in, N); } sink = crc, base, misses);
    printf("| table CRC-32, one byte a step | clang, plain loop | %.3f | 1.0 |\n", base / ((double)N * 50));
    (void)misses;
    free(in);
    free(out1);
    free(out2);
}

// ---------------------------------------------------------------------------------------------------------------
static void bench_matmul(void)
{
    static const size_t sizes[] = { 96, 192, 480, 960 };
    printf("\n## Matrix product of n by n floats (peak: two 16-lane fused multiply-adds a cycle = 64 flops/cycle)\n\n");
    printf("| n | form | M cycles | flops/cycle | share of peak | GFLOP/s | i-j-k / this | bits equal to i-j-k |\n| ---: | --- | ---: | ---: | ---: | ---: | ---: | --- |\n");
    for (size_t s = 0; s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
    {
        const size_t n = sizes[s];
        const unsigned reps = n <= 192 ? 21 : n <= 480 ? 7 : 3;
        const size_t bytes = n * n * sizeof(float);
        float* a = pages(bytes);
        float* b = pages(bytes);
        float* c_ijk = pages(bytes);
        float* c_ikj = pages(bytes);
        float* c_best = pages(bytes);
        float* pack_a = pages(bytes);
        float* pack_b = pages(n * 32 * sizeof(float));
        for (size_t i = 0; i < n * n; i += 1)
        {
            a[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
            b[i] = (float)((int32_t)(rng() >> 40) - (1 << 23)) / 1048576.0f;
        }
        const double flops = 2.0 * (double)n * (double)n * (double)n;
        double base;
        double cycles;
        double misses;
        double t0 = seconds_now();
        TIMED(reps, (void)0, naive_matmul_ijk(n, a, b, c_ijk), base, misses);
        double seconds = (seconds_now() - t0) / reps;
        printf("| %zu | clang, i-j-k | %.1f | %.2f | %.1f%% | %.1f | 1.0 | |\n", n, base / 1e6, flops / base, 100.0 * flops / base / 64.0, flops / seconds / 1e9);
        t0 = seconds_now();
        TIMED(reps, memset(c_ikj, 0, bytes), naive_matmul_ikj(n, a, b, c_ikj), cycles, misses);
        seconds = (seconds_now() - t0) / reps;
        printf("| %zu | clang, i-k-j | %.1f | %.2f | %.1f%% | %.1f | %.1f | %s |\n", n, cycles / 1e6, flops / cycles, 100.0 * flops / cycles / 64.0, flops / seconds / 1e9, base / cycles, memcmp(c_ijk, c_ikj, bytes) == 0 ? "yes" : "NO");
        t0 = seconds_now();
        TIMED(reps, (void)0, best_matmul(n, a, b, c_best, pack_a, pack_b), cycles, misses);
        seconds = (seconds_now() - t0) / reps;
        printf("| %zu | AVX-512, 6 by 32 chains, packed | %.1f | %.2f | %.1f%% | %.1f | %.1f | %s |\n", n, cycles / 1e6, flops / cycles, 100.0 * flops / cycles / 64.0, flops / seconds / 1e9, base / cycles, memcmp(c_ijk, c_best, bytes) == 0 ? "yes" : "NO");
        (void)misses;
        free(a);
        free(b);
        free(c_ijk);
        free(c_ikj);
        free(c_best);
        free(pack_a);
        free(pack_b);
    }
}

// ---------------------------------------------------------------------------------------------------------------
static void bench_sort(void)
{
    enum { ARRAYS = 256, REPS = 101 };
    uint32_t* master = pages(ARRAYS * 16 * 4);
    uint32_t* work = pages(ARRAYS * 16 * 4);
    uint32_t check[16];
    for (uint32_t bits = 0; bits < 65536; bits += 1)
    {
        for (unsigned lane = 0; lane < 16; lane += 1)
        {
            check[lane] = (bits >> lane) & 1u;
        }
        best_sort16(check);
        for (unsigned lane = 1; lane < 16; lane += 1)
        {
            if (check[lane - 1] > check[lane])
            {
                fail("sorting network (0/1 principle)");
            }
        }
    }
    printf("\n## Sort of 16 uint32: insertion sort against a bitonic network (network checked on all 65,536 0/1 inputs)\n\n");
    printf("| input | form | cycles/array | mispredicts/array | insertion sort / this |\n| --- | --- | ---: | ---: | ---: |\n");
    for (unsigned kind = 0; kind < 4; kind += 1)
    {
        const char* name = kind == 0 ? "random" : kind == 1 ? "sorted" : kind == 2 ? "sorted, one pair swapped" : "reversed";
        double base = 0.0;
        for (unsigned f = 0; f < 2; f += 1)
        {
            double cycles;
            double misses;
            rng_state = UINT64_C(0xABCDEF) + kind;
#define SORT_SETUP \
    for (unsigned i = 0; i < ARRAYS; i += 1) \
    { \
        for (unsigned lane = 0; lane < 16; lane += 1) \
        { \
            const uint32_t x = (uint32_t)(rng() >> 32); \
            master[i * 16 + lane] = kind == 0 ? x : kind == 3 ? 0xFFFFFFFFu - (i * 16 + lane) * 1000u : (i * 16 + lane) * 1000u + (x & 255u); \
        } \
        if (kind == 2) \
        { \
            const unsigned at = (unsigned)(rng() % 15u); \
            const uint32_t swap = master[i * 16 + at]; \
            master[i * 16 + at] = master[i * 16 + at + 1]; \
            master[i * 16 + at + 1] = swap; \
        } \
    } \
    memcpy(work, master, ARRAYS * 16 * 4)
            if (f == 0)
            {
                TIMED(REPS, SORT_SETUP, for (unsigned i = 0; i < ARRAYS; i += 1) { naive_sort16(work + i * 16); }, cycles, misses);
                base = cycles;
            }
            else
            {
                SORT_SETUP;
                uint32_t* expected = pages(ARRAYS * 16 * 4);
                memcpy(expected, master, ARRAYS * 16 * 4);
                for (unsigned i = 0; i < ARRAYS; i += 1)
                {
                    naive_sort16(expected + i * 16);
                    best_sort16(work + i * 16);
                }
                if (memcmp(expected, work, ARRAYS * 16 * 4) != 0)
                {
                    fail("sort16");
                }
                free(expected);
                TIMED(REPS, SORT_SETUP, for (unsigned i = 0; i < ARRAYS; i += 1) { best_sort16(work + i * 16); }, cycles, misses);
            }
            printf("| %s | %s | %.1f | %.2f | %.1f |\n", name, f == 0 ? "clang, insertion sort" : "AVX-512, bitonic network", cycles / ARRAYS, misses / ARRAYS, base / cycles);
        }
    }
    free(master);
    free(work);
}

int main(int argc, char** argv)
{
    fd_cycles = perf_open(PERF_COUNT_HW_CPU_CYCLES);
    fd_misses = perf_open(PERF_COUNT_HW_BRANCH_MISSES);
    if (fd_cycles < 0 || fd_misses < 0)
    {
        use_tsc = true;
        printf("perf_event_open failed: cycles below are TSC ticks, and mispredicts read 0\n");
    }
    printf("compiler: %s\n", __VERSION__);
    const double t0 = seconds_now();
    const uint64_t c0 = cycles_now();
    const char* only = argc > 1 ? argv[1] : "";
#define WANT(name) (only[0] == 0 || strcmp(only, name) == 0)
    if (WANT("compact")) bench_compact();
    if (WANT("find")) bench_find();
    if (WANT("prefix")) bench_prefix();
    if (WANT("hist")) bench_hist();
    if (WANT("bytes")) bench_bytes();
    if (WANT("matmul")) bench_matmul();
    if (WANT("sort")) bench_sort();
    const uint64_t c1 = cycles_now();
    const double t1 = seconds_now();
    printf("\nuser cycles %.0f M in %.2f s", (double)(c1 - c0) / 1e6, t1 - t0);
    if (!use_tsc)
    {
        const Reading cycles = perf_read(fd_cycles);
        const Reading misses = perf_read(fd_misses);
        printf("; counters ran %.2f%% (cycles) and %.2f%% (branch misses) of the time they were enabled", 100.0 * (double)cycles.running / (double)cycles.enabled, 100.0 * (double)misses.running / (double)misses.enabled);
    }
    printf("\n");
    return 0;
}
