// What does clang -O3 -march=znver5 do with the loops the design says it leaves scalar?
#include <stddef.h>
#include <stdint.h>

// P1: bit reversal of each byte, the classic three swaps.
void p1_bitrev8(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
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

// P2: 32-bit bit reversal, scalar.
uint32_t p2_bitrev32(uint32_t x)
{
    x = ((x & 0xFFFF0000u) >> 16) | ((x & 0x0000FFFFu) << 16);
    x = ((x & 0xFF00FF00u) >> 8) | ((x & 0x00FF00FFu) << 8);
    x = ((x & 0xF0F0F0F0u) >> 4) | ((x & 0x0F0F0F0Fu) << 4);
    x = ((x & 0xCCCCCCCCu) >> 2) | ((x & 0x33333333u) << 2);
    x = ((x & 0xAAAAAAAAu) >> 1) | ((x & 0x55555555u) << 1);
    return x;
}

// P3: a three-input boolean function over arrays (bitwise select and a majority).
void p3_ternary(uint32_t* restrict out, const uint32_t* restrict a, const uint32_t* restrict b, const uint32_t* restrict c, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = ((a[i] & b[i]) | (~a[i] & c[i])) ^ ((a[i] & b[i]) | (b[i] & c[i]) | (a[i] & c[i]));
    }
}

// P4: Kernighan's bit count.
unsigned p4_popcount(uint64_t x)
{
    unsigned c = 0;
    while (x != 0)
    {
        x &= x - 1;
        c += 1;
    }
    return c;
}

// P5: a polynomial sum.
uint64_t p5_sum(uint64_t n)
{
    uint64_t s = 0;
    for (uint64_t i = 0; i < n; i += 1)
    {
        s += i * i;
    }
    return s;
}

// P6: division and remainder by a constant.
uint32_t p6_div(uint32_t x)
{
    return x / 7u + x % 1000u;
}

// P7: find first zero bit / trailing zeros loop.
unsigned p7_ctz(uint32_t x)
{
    unsigned n = 0;
    while ((x & 1u) == 0u && n < 32u)
    {
        x >>= 1;
        n += 1;
    }
    return n;
}

// P8: stream compaction.
size_t p8_compact(uint32_t* restrict out, const uint32_t* restrict in, size_t n, uint32_t t)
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

// P9: early exit over a pointer of unknown extent.
size_t p9_find(const uint8_t* p, size_t n, uint8_t c)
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

// P10: early exit over an array whose extent the compiler knows.
static uint8_t p10_table[1024];
size_t p10_find_known(uint8_t c)
{
    size_t i;
    for (i = 0; i < 1024; i += 1)
    {
        if (p10_table[i] == c)
        {
            break;
        }
    }
    return i;
}

// P11: prefix sum.
void p11_prefix(uint32_t* a, size_t n)
{
    for (size_t i = 1; i < n; i += 1)
    {
        a[i] += a[i - 1];
    }
}

// P12: table CRC (Sarwate).
extern const uint32_t crc_table[256];
uint32_t p12_crc(uint32_t crc, const uint8_t* p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        crc = crc_table[(crc ^ p[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc;
}

// P13: bitwise CRC.
uint32_t p13_crc_bitwise(uint32_t crc, const uint8_t* p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        crc ^= p[i];
        for (int b = 0; b < 8; b += 1)
        {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return crc;
}

// P14: histogram.
void p14_hist(uint32_t* restrict h, const uint8_t* restrict p, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        h[p[i]] += 1;
    }
}

// P15: a 16-entry lookup table applied to a stream.
void p15_lut16(uint8_t* restrict out, const uint8_t* restrict in, size_t n)
{
    static const uint8_t lut[16] = { '0', '1', '2', '3', '4', '5', '6', '7', '8', '9', 'a', 'b', 'c', 'd', 'e', 'f' };
    for (size_t i = 0; i < n; i += 1)
    {
        out[i] = lut[in[i] & 15u];
    }
}

// P16: naive matrix product, i-j-k, a scalar accumulator.
void p16_matmul_ijk(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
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

// P17: naive matrix product, i-k-j.
void p17_matmul_ikj(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t k = 0; k < n; k += 1)
        {
            float x = a[i * n + k];
            for (size_t j = 0; j < n; j += 1)
            {
                c[i * n + j] += x * b[k * n + j];
            }
        }
    }
}

// P18: count of equal bytes (the repository's count_eq_u8).
size_t p18_count_eq(const uint8_t* a, size_t n, uint8_t v)
{
    size_t c = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        c += a[i] == v;
    }
    return c;
}

// P19: insertion sort of 16 values.
void p19_sort16(uint32_t* a)
{
    for (int i = 1; i < 16; i += 1)
    {
        uint32_t x = a[i];
        int j = i - 1;
        while (j >= 0 && a[j] > x)
        {
            a[j + 1] = a[j];
            j -= 1;
        }
        a[j + 1] = x;
    }
}

// P20: a 2D five-point stencil.
void p20_stencil(size_t n, const float* restrict in, float* restrict out)
{
    for (size_t i = 1; i + 1 < n; i += 1)
    {
        for (size_t j = 1; j + 1 < n; j += 1)
        {
            out[i * n + j] = 0.2f * (in[i * n + j] + in[i * n + j - 1] + in[i * n + j + 1] + in[(i - 1) * n + j] + in[(i + 1) * n + j]);
        }
    }
}
