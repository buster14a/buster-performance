// The S0 loops with S2 clauses. Prefix each object for the in-process comparison.
#include <stdint.h>
#include <stddef.h>

#define JOIN_(x, y) x##y
#define JOIN(x, y) JOIN_(x, y)
#define FN(x) JOIN(PREFIX, x)
#ifndef __SPMD_C__
#define _Foreach for
#define _Reduce(...)
#endif

void FN(axpy)(float* restrict y, const float* restrict x, float a, size_t n)
{
    _Foreach (size_t i = 0; i < n; i += 1)
    {
        y[i] += a * x[i];
    }
}

void FN(clamp)(int32_t* restrict out, const int32_t* restrict a, int32_t lo, int32_t hi, size_t n)
{
    _Foreach (size_t i = 0; i < n; i += 1)
    {
        const int32_t x = a[i] < lo ? lo : a[i];
        out[i] = x > hi ? hi : x;
    }
}

float FN(dot)(float s, const float* restrict x, const float* restrict y, size_t n)
{
    _Foreach (size_t i = 0; i < n; i += 1) _Reduce(+ : s)
    {
        s += x[i] * y[i];
    }
    return s;
}

float FN(dot2)(float s, const float* restrict x, const float* restrict y, size_t n)
{
#pragma STDC FP_CONTRACT OFF
    _Foreach (size_t i = 0; i < n; i += 1) _Reduce(+ : s)
    {
        s += x[i] * y[i];
    }
    return s;
}

uint32_t FN(sum)(uint32_t s, const uint8_t* restrict a, size_t n)
{
    _Foreach (size_t i = 0; i < n; i += 1)
    {
        s += a[i];
    }
    return s;
}
