// The plain C loops the design issue (buster#4964) names, as a programmer writes them.
// Compiled alone with: clang -O3 -march=znver5
#include <stddef.h>
#include <stdint.h>

#define NOINLINE __attribute__((noinline))

// Stream compaction, the issue's `if (c) out[k++] = x`.
NOINLINE size_t naive_compact(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    size_t k = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        if (in[i] < t)
        {
            out[k++] = in[i];
        }
    }
    return k;
}

// The same job as a programmer who knows `out` has room writes it: no branch.
NOINLINE size_t naive_compact_branchless(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
{
    size_t k = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        out[k] = in[i];
        k += in[i] < t;
    }
    return k;
}

// Early exit over a pointer of unknown extent.
NOINLINE size_t naive_find(const uint8_t* p, size_t n, uint8_t c)
{
    size_t i;
    for (i = 0; i < n; i += 1)
    {
        if (p[i] == c)
        {
            break;
        }
    }
    return i;
}

// Prefix sums.
NOINLINE void naive_prefix_u32(uint32_t* a, size_t n)
{
    for (size_t i = 1; i < n; i += 1)
    {
        a[i] += a[i - 1];
    }
}

NOINLINE void naive_prefix_u8(uint8_t* a, size_t n)
{
    for (size_t i = 1; i < n; i += 1)
    {
        a[i] = (uint8_t)(a[i] + a[i - 1]);
    }
}

// Histogram of bytes.
NOINLINE void naive_hist(uint32_t* restrict h, const uint8_t* restrict p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        h[p[i]] += 1;
    }
}

// A 16-entry table applied to a stream.
static const uint8_t hex_digits[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
NOINLINE void naive_lut16(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = hex_digits[in[i] & 15u];
    }
}

// Bit reversal of each byte.
NOINLINE void naive_bitrev8(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        uint8_t x = in[i];
        x = (uint8_t)(((x & 0xF0u) >> 4) | ((x & 0x0Fu) << 4));
        x = (uint8_t)(((x & 0xCCu) >> 2) | ((x & 0x33u) << 2));
        x = (uint8_t)(((x & 0xAAu) >> 1) | ((x & 0x55u) << 1));
        out[i] = x;
    }
}

// Table CRC-32 (Sarwate), one byte a step.
NOINLINE uint32_t naive_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        crc = table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc;
}

// Matrix product, i-j-k with a scalar accumulator.
NOINLINE void naive_matmul_ijk(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t j = 0; j < n; j += 1)
        {
            float s = 0.0f;
            for (size_t k = 0; k < n; k += 1)
            {
                s += a[i * n + k] * b[k * n + j];
            }
            c[i * n + j] = s;
        }
    }
}

// Matrix product, i-k-j, the order a programmer picks for the cache. `c` starts at zero.
NOINLINE void naive_matmul_ikj(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t k = 0; k < n; k += 1)
        {
            const float x = a[i * n + k];
            for (size_t j = 0; j < n; j += 1)
            {
                c[i * n + j] += x * b[k * n + j];
            }
        }
    }
}

// Insertion sort of 16 values.
NOINLINE void naive_sort16(uint32_t* a)
{
    for (int i = 1; i < 16; i += 1)
    {
        const uint32_t x = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > x)
        {
            a[j + 1] = a[j];
            j -= 1;
        }
        a[j + 1] = x;
    }
}
