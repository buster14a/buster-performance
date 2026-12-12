#include <stddef.h>
#include <stdint.h>
// Early exit where the extent is known to the compiler (a global array of 1024 bytes).
uint8_t q1_table[1024];
size_t q1_find_known(uint8_t c)
{
    size_t i;
    for (i = 0; i < 1024; i += 1)
    {
        if (q1_table[i] == c)
        {
            break;
        }
    }
    return i;
}
// Early exit through a pointer to an array type parameter with static extent.
size_t q2_find_static(const uint8_t p[static 1024], uint8_t c)
{
    size_t i;
    for (i = 0; i < 1024; i += 1)
    {
        if (p[i] == c)
        {
            break;
        }
    }
    return i;
}
// strlen-like sentinel loop.
size_t q3_len(const char* s)
{
    size_t n = 0;
    while (s[n] != 0)
    {
        n += 1;
    }
    return n;
}
// Byte-wise copy and fill loops (idioms).
void q4_copy(char* restrict d, const char* restrict s, size_t n)
{
    for (size_t i = 0; i < n; i += 1)
    {
        d[i] = s[i];
    }
}
// Conditional sum (masked reduction).
uint64_t q5_condsum(const uint32_t* a, size_t n, uint32_t t)
{
    uint64_t s = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        if (a[i] < t)
        {
            s += a[i];
        }
    }
    return s;
}
// Naive transpose.
void q6_transpose(size_t n, const float* restrict a, float* restrict b)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t j = 0; j < n; j += 1)
        {
            b[j * n + i] = a[i * n + j];
        }
    }
}
// Matrix product with the accumulator in memory, i-j-k.
void q7_matmul_mem(size_t n, const float* restrict a, const float* restrict b, float* restrict c)
{
    for (size_t i = 0; i < n; i += 1)
    {
        for (size_t j = 0; j < n; j += 1)
        {
            for (size_t k = 0; k < n; k += 1)
            {
                c[i * n + j] += a[i * n + k] * b[k * n + j];
            }
        }
    }
}
// Integer dot product (reduction clang may reorder).
uint32_t q8_dot(const uint32_t* a, const uint32_t* b, size_t n)
{
    uint32_t s = 0;
    for (size_t i = 0; i < n; i += 1)
    {
        s += a[i] * b[i];
    }
    return s;
}
