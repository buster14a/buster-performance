// Second and third hand-written forms of the 32-bit prefix sum, to check that best.c's 3.1x is not one kernel's
// accident. Built and run apart from the main table:
//   clang -O3 -march=znver5 prefix2.c naive.o best.o -o prefix2 && taskset -c 2 ./prefix2
#define _GNU_SOURCE
#include <immintrin.h>
#include <linux/perf_event.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

void naive_prefix_u32(uint32_t* a, size_t n);
void best_prefix_u32(uint32_t* a, size_t n);

// In-lane steps with byte shifts (no cross-lane permute), then the three lower lanes' totals spread across lanes.
__attribute__((noinline)) static void prefix_inlane(uint32_t* a, size_t n)
{
    const __m512i zero = _mm512_setzero_si512();
    const __m512i last = _mm512_set1_epi32(15);
    __m512i carry = zero;
    size_t i = 0;
    for (; i + 16 <= n; i += 16)
    {
        __m512i x = _mm512_loadu_si512(a + i);
        x = _mm512_add_epi32(x, _mm512_bslli_epi128(x, 4));
        x = _mm512_add_epi32(x, _mm512_bslli_epi128(x, 8));
        const __m512i totals = _mm512_shuffle_epi32(x, _MM_PERM_DDDD);
        __m512i before = _mm512_alignr_epi64(totals, zero, 6);
        before = _mm512_add_epi32(before, _mm512_alignr_epi64(before, zero, 6));
        before = _mm512_add_epi32(before, _mm512_alignr_epi64(before, zero, 4));
        x = _mm512_add_epi32(x, before);
        _mm512_storeu_si512(a + i, _mm512_add_epi32(x, carry));
        carry = _mm512_add_epi32(carry, _mm512_permutexvar_epi32(last, x));
    }
    uint32_t sum = (uint32_t)_mm_cvtsi128_si32(_mm512_castsi512_si128(carry));
    for (; i < n; i += 1)
    {
        sum += a[i];
        a[i] = sum;
    }
}

// 256-bit registers, eight lanes a step: three steps, in case the 512-bit cross-lane permutes are what bounds it.
__attribute__((noinline)) static void prefix_ymm(uint32_t* a, size_t n)
{
    const __m256i zero = _mm256_setzero_si256();
    const __m256i last = _mm256_set1_epi32(7);
    __m256i carry = zero;
    size_t i = 0;
    for (; i + 8 <= n; i += 8)
    {
        __m256i x = _mm256_loadu_si256((const __m256i*)(a + i));
        x = _mm256_add_epi32(x, _mm256_bslli_epi128(x, 4));
        x = _mm256_add_epi32(x, _mm256_bslli_epi128(x, 8));
        const __m256i low_total = _mm256_shuffle_epi32(x, _MM_PERM_DDDD);
        x = _mm256_add_epi32(x, _mm256_permute2x128_si256(low_total, low_total, 0x08));
        _mm256_storeu_si256((__m256i*)(a + i), _mm256_add_epi32(x, carry));
        carry = _mm256_add_epi32(carry, _mm256_permutevar8x32_epi32(x, last));
    }
    uint32_t sum = (uint32_t)_mm_cvtsi128_si32(_mm256_castsi256_si128(carry));
    for (; i < n; i += 1)
    {
        sum += a[i];
        a[i] = sum;
    }
}

static int fd = -1;
static uint64_t cycles(void)
{
    uint64_t v = 0;
    if (fd < 0 || read(fd, &v, 8) != 8)
    {
        v = __rdtsc();
    }
    return v;
}

static int compare(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return (x > y) - (x < y);
}

int main(void)
{
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.type = PERF_TYPE_HARDWARE;
    attr.size = sizeof(attr);
    attr.config = PERF_COUNT_HW_CPU_CYCLES;
    attr.exclude_kernel = 1;
    attr.exclude_hv = 1;
    fd = (int)syscall(SYS_perf_event_open, &attr, 0, -1, -1, 0);
    enum { N = 4096, CALLS = 200, REPS = 51 };
    static uint32_t a[N] __attribute__((aligned(64)));
    static uint32_t b[N] __attribute__((aligned(64)));
    static const struct { const char* name; void (*function)(uint32_t*, size_t); } forms[] = {
        { "clang, plain loop", naive_prefix_u32 },
        { "AVX-512, four cross-lane steps (best.c)", best_prefix_u32 },
        { "AVX-512, two in-lane steps then lane totals", prefix_inlane },
        { "AVX2 registers, eight lanes", prefix_ymm },
    };
    printf("%s\n| form | cycles/element | plain loop / this |\n| --- | ---: | ---: |\n", fd < 0 ? "(TSC ticks: perf_event_open failed)" : "");
    double base = 0.0;
    for (size_t f = 0; f < sizeof(forms) / sizeof(forms[0]); f += 1)
    {
        for (size_t i = 0; i < N; i += 1)
        {
            a[i] = (uint32_t)(i * 2654435761u) ^ 0x5bd1e995u;
            b[i] = a[i];
        }
        naive_prefix_u32(a, N);
        forms[f].function(b, N);
        if (memcmp(a, b, sizeof(a)) != 0)
        {
            printf("MISMATCH %s\n", forms[f].name);
            return 1;
        }
        uint64_t samples[REPS];
        for (unsigned rep = 0; rep < REPS; rep += 1)
        {
            const uint64_t c0 = cycles();
            for (unsigned call = 0; call < CALLS; call += 1)
            {
                forms[f].function(b, N);
            }
            samples[rep] = cycles() - c0;
        }
        qsort(samples, REPS, sizeof(samples[0]), compare);
        const double per = (double)samples[REPS / 2] / ((double)N * CALLS);
        if (f == 0)
        {
            base = per;
        }
        printf("| %s | %.3f | %.1f |\n", forms[f].name, per, base / per);
    }
    return 0;
}
