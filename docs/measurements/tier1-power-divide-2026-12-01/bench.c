// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#define _POSIX_C_SOURCE 200809L
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef void Kernel(void*, const void*, unsigned long);
#define DECLARE(name) extern Kernel name, baseline_##name, reference_##name
DECLARE(udiv32);
DECLARE(sdiv32);
DECLARE(srem32);
DECLARE(urem32);
DECLARE(sdiv64);
DECLARE(urem64);
DECLARE(udiv7_control);
DECLARE(shift_left32);
DECLARE(local_sdiv32);
DECLARE(local_urem64);

typedef struct
{
    const char* name;
    unsigned long width;
    Kernel* builds[2];
    Kernel* reference;
} Case;

#define CASE(name, width) { #name, width, { baseline_##name, name }, reference_##name }
static const Case cases[] = {
    CASE(udiv32, 4), CASE(sdiv32, 4), CASE(srem32, 4), CASE(urem32, 4),
    CASE(sdiv64, 8), CASE(urem64, 8), CASE(udiv7_control, 4),
    CASE(shift_left32, 4), CASE(local_sdiv32, 4), CASE(local_urem64, 8),
};

static void fill(void* storage, unsigned long bytes, unsigned long width)
{
    static const uint64_t edges[] = {
        0, UINT64_MAX, INT64_MAX, UINT64_C(1) << 63, UINT64_C(0x800000007fffffff),
        UINT64_C(0x7fffffff80000000), UINT64_C(0xfffffff1ffffffef), 15, 16, 17,
        (UINT64_C(1) << 40) - 1, UINT64_C(1) << 40, (UINT64_C(1) << 40) + 1,
    };
    uint64_t state = 0x9e3779b97f4a7c15ULL;
    for (unsigned long i = 0; i < bytes / 8; i += 1)
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        const uint64_t bits = i < sizeof(edges) / sizeof(edges[0]) ? edges[i] : state;
        if (width == 8)
        {
            ((uint64_t*)storage)[i] = bits;
        }
        else
        {
            ((uint32_t*)storage)[2 * i] = (uint32_t)bits;
            ((uint32_t*)storage)[2 * i + 1] = (uint32_t)(bits >> 32);
        }
    }
}

static int check(const Case* c, Kernel* run)
{
    union Buffer { uint32_t words[512]; uint64_t qwords[256]; };
    _Alignas(64) union Buffer data, oracle;
    unsigned char* actual = c->width == 8 ? (unsigned char*)data.qwords : (unsigned char*)data.words;
    unsigned char* expected = c->width == 8 ? (unsigned char*)oracle.qwords : (unsigned char*)oracle.words;
    static const int offsets[] = { -80, -8, -1, 0, 1, 8, 80 };
    int ok = 1;
    for (unsigned long i = 0; ok && i < sizeof(offsets) / sizeof(offsets[0]); i += 1)
    {
        for (unsigned long n = 0; ok && n <= 65; n += 1)
        {
            fill(actual, sizeof(data), c->width);
            const unsigned long src = c->width * 80;
            fill(actual + src, sizeof(data) - src, c->width);
            memcpy(expected, actual, sizeof(data));
            const unsigned long dst = c->width * (unsigned long)(80 + offsets[i]);
            run(actual + dst, actual + src, n);
            c->reference(expected + dst, expected + src, n);
            ok = memcmp(actual, expected, sizeof(data)) == 0;
            if (!ok)
            {
                fprintf(stderr, "%s mismatch, length %lu, displacement %d\n", c->name, n, offsets[i]);
            }
        }
    }
    return ok;
}

static uint64_t ns(void)
{
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC_RAW, &now);
    return (uint64_t)now.tv_sec * UINT64_C(1000000000) + (uint64_t)now.tv_nsec;
}

int main(int argc, char** argv)
{
    const unsigned long rounds = argc == 2 ? strtoul(argv[1], NULL, 10) : 11;
    static const unsigned long sizes[] = { 8, 2048, 1048576 };
    const unsigned long max_bytes = sizes[2] * 8;
    unsigned char* input = aligned_alloc(64, max_bytes);
    unsigned char* output = aligned_alloc(64, max_bytes);
    unsigned char* expected = aligned_alloc(64, max_bytes);
    int ok = input != NULL && output != NULL && expected != NULL;
    if (ok)
    {
        memset(output, 0, max_bytes);
    }
    for (unsigned long i = 0; ok && i < sizeof(cases) / sizeof(cases[0]); i += 1)
    {
        const Case* c = &cases[i];
        fill(input, max_bytes, c->width);
        ok = check(c, c->builds[0]) && check(c, c->builds[1]);
        for (unsigned long s = 0; ok && s < sizeof(sizes) / sizeof(sizes[0]); s += 1)
        {
            const unsigned long n = sizes[s];
            const unsigned long repeats = (1UL << 24) / n;
            c->reference(expected, input, n);
            for (unsigned long round = 0; ok && round <= rounds; round += 1)
            {
                for (unsigned long position = 0; ok && position < 2; position += 1)
                {
                    const unsigned long version = (round + position + i + s) & 1;
                    Kernel* run = c->builds[version];
                    memset(output, 0xa5, n * c->width);
                    run(output, input, n);
                    const uint64_t start = ns();
                    for (unsigned long r = 0; r < repeats; r += 1)
                    {
                        run(output, input, n);
                    }
                    const uint64_t elapsed = ns() - start;
                    ok = memcmp(output, expected, n * c->width) == 0;
                    if (ok && round != 0)
                    {
                        printf("%lu\t%lu\t%s\t%s\t%lu\t%lu\t%" PRIu64 "\n",
                               round, position, version == 0 ? "before" : "after", c->name, n, repeats, elapsed);
                    }
                }
            }
        }
    }
    free(expected);
    free(output);
    free(input);
    return ok ? 0 : 1;
}
