// T1 to T4's timed loops as an ISPC programmer writes them. Every float result adds its terms in the plain loop's order.
#define N ((uniform int32)n)
#ifdef NOFMA
#define FN(x) x##_nofma
#else
#define FN(x) x
#endif
export void FN(plain_matmul_f32)(uniform uint64 n, const uniform float a[], const uniform float b[], uniform float c[])
{
    for (uniform int32 i = 0; i < N; ++i) { foreach (j = 0 ... N) { float s = 0; for (uniform int32 k = 0; k < N; ++k) { s += a[i * N + k] * b[k * N + j]; } c[i * N + j] = s; } }
}
export void FN(plain_matmul_f64)(uniform uint64 n, const uniform double a[], const uniform double b[], uniform double c[])
{
    for (uniform int32 i = 0; i < N; ++i) { foreach (j = 0 ... N) { double s = 0; for (uniform int32 k = 0; k < N; ++k) { s += a[i * N + k] * b[k * N + j]; } c[i * N + j] = s; } }
}
export void FN(plain_fir_f32)(uniform float y[], const uniform float x[], const uniform float h[], uniform uint64 outputs, uniform uint64 taps)
{
    foreach (i = 0 ... (uniform int32)outputs) { float s = 0; for (uniform int32 j = 0; j < (uniform int32)taps; ++j) { s += h[j] * x[i + j]; } y[i] = s; }
}
#ifndef NOFMA
export void plain_matvec_f32(uniform uint64 n, const uniform float a[], const uniform float x[], uniform float y[])
{
    foreach (i = 0 ... N) { float s = 0; for (uniform int32 k = 0; k < N; ++k) { s += a[i * N + k] * x[k]; } y[i] = s; }
}
export uniform uint64 naive_compact(uniform uint32 dst[], const uniform uint32 src[], uniform uint64 n, uniform uint32 t)
{
    uniform uint64 k = 0; foreach (i = 0 ... N) { const uint32 v = src[i]; if (v < t) { k += packed_store_active(&dst[k], v); } } return k;
}
export uniform uint64 plain_compact_u64(uniform uint64 dst[], const uniform uint64 src[], uniform uint64 n, uniform uint64 t)
{
    uniform uint64 k = 0; foreach (i = 0 ... N) { const uint64 v = src[i]; if (v < t) { k += packed_store_active(&dst[k], v); } } return k;
}
export uniform uint64 naive_find(const uniform uint8 p[], uniform uint64 n, uniform uint8 c)
{
    uniform uint64 i = 0;
    for (; i + programCount <= n; i += programCount) { const bool hit = p[i + programIndex] == c; if (any(hit)) { return i + (uniform uint64)count_trailing_zeros((uniform int64)packmask(hit)); } }
    for (; i < n; ++i) { if (p[i] == c) { return i; } }
    return n;
}
static const uniform uint8 digits[16] = { 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 97, 98, 99, 100, 101, 102 };
export void naive_lut16(uniform uint8 dst[], const uniform uint8 src[], uniform uint64 n) { foreach (i = 0 ... N) { dst[i] = digits[src[i] & 15]; } }
export void t4_lut64_ptr_arr(uniform uint8 dst[], const uniform uint8 src[], const uniform uint8 table[], uniform uint64 n) { foreach (i = 0 ... N) { dst[i] = table[src[i] & 63]; } }
export void t4_lut256_ptr_arr(uniform uint8 dst[], const uniform uint8 src[], const uniform uint8 table[], uniform uint64 n) { foreach (i = 0 ... N) { dst[i] = table[src[i]]; } }
export void plain_lut64(uniform uint8 dst[], const uniform uint8 src[], const uniform uint8 table[], uniform uint64 n) { foreach (i = 0 ... N) { dst[i] = table[src[i] & 63]; } }
export void plain_lut256(uniform uint8 dst[], const uniform uint8 src[], const uniform uint8 table[], uniform uint64 n) { foreach (i = 0 ... N) { dst[i] = table[src[i]]; } }
#endif
