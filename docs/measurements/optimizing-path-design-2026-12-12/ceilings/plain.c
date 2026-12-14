// Plain C loops for the second set of ceilings (buster#4964's redesign), as a programmer writes them.
// Compiled twice: clang -O3 -march=znver5 (SUFFIX empty), and with -ffp-contract=off -DSUFFIX=_nofma.
#include <stddef.h>
#include <stdint.h>

#ifndef SUFFIX
#define SUFFIX
#endif
#define NAME2(a, b) a##b
#define NAME1(a, b) NAME2(a, b)
#define NAME(a) NAME1(a, SUFFIX)
#define NOINLINE __attribute__((noinline))

// Matrix product, i-j-k, a scalar accumulator.
NOINLINE void NAME(plain_matmul_f32)(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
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

NOINLINE void NAME(plain_matmul_f64)(size_t n, const double* restrict a, const double* restrict b, double* restrict c)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t j = 0; j < n; j += 1)
        {
            double s = 0.0;
            for (size_t k = 0; k < n; k += 1)
            {
                s += a[i * n + k] * b[k * n + j];
            }
            c[i * n + j] = s;
        }
    }
}

// Matrix times vector: one strict sum a row.
NOINLINE void NAME(plain_matvec_f32)(size_t n, const float* restrict a, const float* restrict x, float* restrict y)
{
    for (size_t i = 0; i < n; i += 1)
    {
        float s = 0.0f;
        for (size_t k = 0; k < n; k += 1)
        {
            s += a[i * n + k] * x[k];
        }
        y[i] = s;
    }
}

// FIR filter: one strict sum an output.
NOINLINE void NAME(plain_fir_f32)(float* restrict y, const float* restrict x, const float* restrict h, size_t outputs, size_t taps)
{
    for (size_t i = 0; i < outputs; i += 1)
    {
        float s = 0.0f;
        for (size_t j = 0; j < taps; j += 1)
        {
            s += h[j] * x[i + j];
        }
        y[i] = s;
    }
}

#ifndef PLAIN_FLOAT_ONLY
// Table CRC-32 (Sarwate), one byte a step, on the raw state.
NOINLINE uint32_t plain_crc(const uint32_t* restrict table, uint32_t crc, const uint8_t* restrict p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        crc = table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc;
}

// Compaction of bytes and of 64-bit elements.
NOINLINE size_t plain_compact_u8(uint8_t* restrict out, const uint8_t* restrict in, size_t n, uint8_t t)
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

NOINLINE size_t plain_compact_u64(uint64_t* restrict out, const uint64_t* restrict in, size_t n, uint64_t t)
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

// Tables of 64 and of 256 bytes applied to a stream.
NOINLINE void plain_lut64(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = table[in[i] & 63u];
    }
}

NOINLINE void plain_lut256(uint8_t* restrict out, const uint8_t* restrict in, const uint8_t* restrict table, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = table[in[i]];
    }
}
#endif
