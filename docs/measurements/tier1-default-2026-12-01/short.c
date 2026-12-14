/* Compile separately from kernels.c. Compare calls below, at and above each SIMD width. */
#define _POSIX_C_SOURCE 200809L
#include "kernels.h"
#include <inttypes.h>
#include <stdio.h>
#include <time.h>

static int32_t a[256], b[256], dst[256];
static uint8_t bytes[256], copy[256];
static volatile uint64_t consumed;

static uint64_t ns(void)
{
    struct timespec value;
    clock_gettime(CLOCK_MONOTONIC, &value);
    return (uint64_t)value.tv_sec * 1000000000 + value.tv_nsec;
}

int main(void)
{
    const size_t lengths[] = {0, 1, 7, 15, 16, 17, 31, 32, 63, 64, 65, 128, 256};
    const char *names[] = {"sum_u8", "add_i32", "copy_u8"};
    for (size_t i = 0; i < 256; ++i) {
        a[i] = (int32_t)i - 13;
        b[i] = 77 - (int32_t)i;
        bytes[i] = (uint8_t)(i * 13);
    }
    for (size_t k = 0; k < 3; ++k) {
        for (size_t l = 0; l < sizeof(lengths) / sizeof(*lengths); ++l) {
            size_t n = lengths[l];
            const unsigned reps = 300000;
            uint64_t best = UINT64_MAX;
            uint64_t sum = 0;
            for (unsigned sample = 0; sample < 7; ++sample) {
                uint64_t begin = ns();
                sum = 0;
                switch (k) {
                case 0:
                    for (unsigned r = 0; r < reps; ++r) sum += k_sum_u8(bytes, n);
                    break;
                case 1:
                    for (unsigned r = 0; r < reps; ++r) k_add_i32(dst, a, b, n);
                    break;
                case 2:
                    for (unsigned r = 0; r < reps; ++r) k_copy_u8(copy, bytes, n);
                    break;
                }
                uint64_t elapsed = ns() - begin;
                if (elapsed < best) best = elapsed;
                consumed = sum;
            }
            uint64_t digest = sum;
            for (size_t i = 0; i < n; ++i) digest = digest * 33u + (uint32_t)dst[i] + copy[i];
            printf("%s\t%zu\t%.5f\t%016" PRIx64 "\n", names[k], n, (double)best / reps, digest);
        }
    }
    return 0;
}
